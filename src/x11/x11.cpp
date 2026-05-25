#include <X11/X.h>
#include <X11/Xlib.h>
#include <agt/backend/x11.hpp>

#include <X11/XKBlib.h>
#include <X11/Xlib-xcb.h>
#include <X11/extensions/XKB.h>
#include <X11/Xutil.h>
#include <xkbcommon/xkbcommon-x11.h>
#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>

#include <unistd.h>
#include <chrono>
#include <sys/timerfd.h>

using namespace dwhbll::debug;
using namespace dwhbll::console;

namespace agt::x11 {

static uint64_t now() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

Backend::Backend(utils::EventLoop& el) {
    dpy = XOpenDisplay(NULL);
    if (!dpy)
        panic("x11: failed to open display");
    
    scr = DefaultScreen(dpy);
    wm_delete_window = XInternAtom(dpy, "WM_DELETE_WINDOW", False);

    XSync(dpy, false);
    drain_events();

    xcb_connection_t* conn = XGetXCBConnection(dpy);

    if (!xkb_x11_setup_xkb_extension(
            conn, 
            XKB_X11_MIN_MAJOR_XKB_VERSION,
            XKB_X11_MIN_MINOR_XKB_VERSION,
            XKB_X11_SETUP_XKB_EXTENSION_NO_FLAGS,
            nullptr, nullptr, nullptr, nullptr)) {
        panic("x11: failed to setup XKB extension");
    }
    XSync(dpy, false);

    keyboard.setKeymapFromX11(conn);

    int xkb_base_event;
    int xkb_base_error;
    if (!XkbQueryExtension(dpy, nullptr, &xkb_base_event, &xkb_base_error, nullptr, nullptr))
        panic("x11: XKB extension not available");

    XkbSelectEvents(dpy, XkbUseCoreKbd, XkbStateNotifyMask | XkbNewKeyboardNotifyMask | XkbMapNotifyMask,
                    XkbStateNotifyMask | XkbNewKeyboardNotifyMask | XkbMapNotifyMask);
    xkb_event_base = xkb_base_event;

    int fd = ConnectionNumber(dpy);
    el.pre_poll.subscribe([&](auto unsub) {
        drain_events();
    });

    el.add(fd, EPOLLIN, [this](uint32_t) {
        drain_events();
    });

    int timer = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK);

    itimerspec spec{};
    spec.it_interval.tv_sec = 0;
    spec.it_interval.tv_nsec = 16 * 1000 * 1000; // 16ms
    spec.it_value = spec.it_interval;

    timerfd_settime(timer, 0, &spec, nullptr);

    el.add(timer, EPOLLIN, [&, timer](uint32_t e) {
        uint64_t expirations;
        read(timer, &expirations, sizeof(expirations));

        uint64_t t = now();

        for (auto& [xid, win] : windows) {
            auto* w = static_cast<Window*>(win);

            if (!w->mapped) continue;

            uint64_t diff = t - w->last_frame_ms;
            w->last_frame_ms = t;
            w->frame(diff);
        }
    });
}

void Backend::register_window(::Window xid, backend::Window* win) {
    windows[xid] = win;
}

void Backend::unregister_window(::Window xid) {
    windows.erase(xid);
}

backend::WindowPtr Backend::create_window(uint32_t width, uint32_t height,
                                          std::string title) {
    return std::make_unique<Window>(*this, width, height, std::move(title));
}

void Backend::drain_events() {
    while (XPending(dpy)) {
        XEvent ev;
        XNextEvent(dpy, &ev);

        if (ev.type == xkb_event_base) {
            keyboard.updateState(&ev);
            continue;
        }

        ::Window target = ev.xany.window;
        auto it = windows.find(target);
        if (it == windows.end()) continue;

        static_cast<Window*>(it->second)->handle_event(ev);
    }
}

Window::Window(Backend& backend_, uint32_t width, uint32_t height, std::string title)
    : backend(backend_), 
      dpy((::Display*) backend_.native_display()) {
    state.width = width;
    state.height = height;

    int screen = backend.screen();
    XVisualInfo vinfo;
    if(!XMatchVisualInfo(dpy, screen, 32, TrueColor, &vinfo)) {
        vinfo.visual = DefaultVisual(dpy, screen);
        vinfo.depth = DefaultDepth(dpy, screen);
    }

    XSetWindowAttributes attrs{};
    attrs.colormap = XCreateColormap(dpy, RootWindow(dpy, screen), vinfo.visual, AllocNone);
    attrs.background_pixel = 0;
    attrs.border_pixel = 0;
    attrs.event_mask = ExposureMask
                     | StructureNotifyMask
                     | KeyPressMask
                     | KeyReleaseMask
                     | ButtonPressMask
                     | ButtonReleaseMask
                     | PointerMotionMask;

    win = XCreateWindow(
        dpy,
        RootWindow(dpy, screen),
        0, 0,
        width, height,
        0,
        vinfo.depth,
        InputOutput,
        vinfo.visual,
        CWEventMask | CWColormap | CWBackPixel | CWBorderPixel,
        &attrs
    );

    wm_delete = backend.wm_delete_window;
    XSetWMProtocols(dpy, win, &wm_delete, 1);

    XStoreName(dpy, win, title.c_str());
    backend.register_window(win, this);
    handle_valid = true;
}

void Window::show() {
    XMapWindow(dpy, win);
    XSync(dpy, false);
    backend.drain_events();
}

input::MouseButton from_x11_button(uint32_t x11_button) {
    if(x11_button == 0)
        trace("x11: received AnyButton?");
    else if(x11_button - 1 <= static_cast<int>(input::MouseButton::SCROLL_RIGHT))
        trace("x11: received button press '{}'", x11_button);
    return static_cast<input::MouseButton>(x11_button - 1);
}

void Window::handle_event(const XEvent& ev) {
    switch (ev.type) {
        case Expose:
            trace("x11: Expose");
            if (ev.xexpose.count == 0)
                frame(0);
            break;
        case MapNotify:
            trace("x11: MapNotify");
            if(mapped) break;
            mapped = true;
            last_frame_ms = now();
            frame(0);
            break;
        case ConfigureNotify: {
            trace("x11: ConfigureNotify");
            uint32_t w = static_cast<uint32_t>(ev.xconfigure.width);
            uint32_t h = static_cast<uint32_t>(ev.xconfigure.height);
            if (w == state.width && h == state.height) return;
            state.width  = w;
            state.height = h;
            resize(w, h);
            break;
        }
        case ClientMessage:
            trace("x11: ClientMessage");
            // WM_DELETE_WINDOW
            if (static_cast<::Atom>(ev.xclient.data.l[0]) == wm_delete)
                close();
            break;
        case ButtonPress:
            // trace("x11: ButtonPress {}", ev.xbutton.button);
            input.mouse_down(from_x11_button(ev.xbutton.button));
            break;
        case ButtonRelease:
            // trace("x11: ButtonRelease {}", ev.xbutton.button);
            input.mouse_up(from_x11_button(ev.xbutton.button));
            break;
        case KeyPress:
            // trace("x11: KeyPress");
            backend.keyboard.feedKey(ev.xkey.keycode, true, input);
            break;
        case KeyRelease:
            // trace("x11: KeyRelease");
            backend.keyboard.feedKey(ev.xkey.keycode, false, input);
            break;
        case MotionNotify:
            input.mouse_move({ now(), { ev.xmotion.x, ev.xmotion.y } });
            // trace("x11: MotionNotify");
            break;
        default:
            trace("x11: unknown event ({})", ev.type);
            break;
    }
}

}
