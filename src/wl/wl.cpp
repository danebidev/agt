#include <agt/backend/wl.hpp>
#include <agt/backend/wl-input.hpp>

#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>

namespace agt::wl {

using namespace dwhbll::debug;
using namespace dwhbll::console;

void xdg_wm_base_ping(void* data, xdg_wm_base* xdg_wm_base, uint32_t serial) {
    TRACE_FUNC();
    xdg_wm_base_pong(xdg_wm_base, serial);
}

const xdg_wm_base_listener xdg_wm_base_list = {
    .ping = xdg_wm_base_ping
};

void wl_registry_global(void *data, wl_registry *registry, uint32_t name,
                        const char *interface, uint32_t version) {
    TRACE_FUNC("{} (version {})", interface, version);

    // This prevents other code (like user's code) from binding
    // other globals so ideally there would be a better way
    Backend *display = static_cast<Backend*>(data);

    if(std::string(interface) == wl_compositor_interface.name) {
        TRACE_FUNC("binding wl_compositor (version 5)");
        display->wl_compositor.reset((wl_compositor*) wl_registry_bind(registry, name,
                                                        &wl_compositor_interface, 5));
    }
    else if(std::string(interface) == xdg_wm_base_interface.name) {
        TRACE_FUNC("binding xdg_wm_base (version 5)");
        display->xdg_wm_base.reset((xdg_wm_base*) wl_registry_bind(registry, name,
                                                        &xdg_wm_base_interface, 5));
        xdg_wm_base_add_listener(display->xdg_wm_base.get(), &xdg_wm_base_list, nullptr);
    }
    else if(std::string(interface) == wp_fractional_scale_manager_v1_interface.name) {
        TRACE_FUNC("binding wp_fractional_scale_manager_v1 (version 1)");
        display->fractional_scale_manager.reset(
            (wp_fractional_scale_manager_v1*) wl_registry_bind(registry, name,
                &wp_fractional_scale_manager_v1_interface, 1));
    }
    else if(std::string(interface) == wp_viewporter_interface.name) {
        TRACE_FUNC("binding wp_viewporter (version 1)");
        display->wp_viewporter.reset(
            (wp_viewporter*) wl_registry_bind(registry, name,
                &wp_viewporter_interface, 1));
    }

    if (display->input_manager)
        display->input_manager->handle_global(interface, name, version);
}

void wl_registry_global_remove(void *data, wl_registry *registry, uint32_t name) {}

const wl_registry_listener wl_registry_list = {
    .global = wl_registry_global,
    .global_remove = wl_registry_global_remove,
};

Backend::Backend(utils::EventLoop& el_)
    : wl_display(nullptr, &wl_display_disconnect),
      wl_registry(nullptr, &wl_registry_destroy),
      xdg_wm_base(nullptr, &xdg_wm_base_destroy),
      wl_compositor(nullptr, &wl_compositor_destroy),
      el(el_) {
    TRACE_FUNC("connecting to wl display");
    wl_display.reset(wl_display_connect(nullptr));
    if(!wl_display)
        dwhbll::debug::panic("wl: failed to connect to display");

    TRACE_FUNC("getting registry");
    wl_registry.reset(wl_display_get_registry(wl_display.get()));
    if(!wl_registry)
        dwhbll::debug::panic("wl: failed to create registry");

    wl_registry_add_listener(wl_registry.get(), &wl_registry_list, this);

    input_manager = std::make_unique<InputManager>(*this);

    wl_display_roundtrip(wl_display.get());

    if(!wl_compositor)
        dwhbll::debug::panic("wl: compositor not found");
    if(!xdg_wm_base)
        dwhbll::debug::panic("wl: xdg_wm_base not found");

    int fd = wl_display_get_fd(wl_display.get());

    el.pre_poll.subscribe([&](auto unsub) {
        wl_display_dispatch_pending(wl_display.get());
        wl_display_flush(wl_display.get());
    });

    el.add(fd, EPOLLIN, [&](uint32_t events) {
        if(events & (EPOLLHUP | EPOLLERR)) {
            ERROR_FUNC("{}", events);
        } else if(events & EPOLLIN) {
            wl_display_dispatch(wl_display.get());
        } else {
            panic("Invalid event");
        }
    });
}

Backend::~Backend() {}

backend::WindowPtr Backend::create_window(uint32_t width, uint32_t height,
                                          std::string title) {
    return std::make_unique<Window>(*this, width, height);
}

} // namespace agt::wl
