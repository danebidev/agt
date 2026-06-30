#include <agt/backend/wl.hpp>

#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>

#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cmath>

namespace agt::wl {

using namespace dwhbll::console;

void wl_surface_frame(void* data, wl_callback* cb, uint32_t time);

const struct wl_callback_listener wl_surface_frame_list = {
    .done = wl_surface_frame
};

void wl_surface_frame(void* data, wl_callback* cb, uint32_t time) {
    Window* window = static_cast<Window*>(data);
    ASSERT(cb == window->frame_cb);
    wl_callback_destroy(window->frame_cb);

    window->frame_cb = wl_surface_frame(window->wl_surface.get());
    wl_callback_add_listener(window->frame_cb, &wl_surface_frame_list, window);

    int diff = time - window->last_frame_time;
    if(window->last_frame_time == 0)
        diff = 0;
    window->last_frame_time = time;
    window->frame(diff);
}

void xdg_surface_configure(void* data, xdg_surface* surface, uint32_t serial) {
    TRACE_FUNC();

    Window* window = static_cast<Window*>(data);

    if(window->state != window->pending_state) {
        window->state = window->pending_state;
        if(window->egl_window) {
            uint32_t buf_w = std::round(window->state.width * window->scale);
            uint32_t buf_h = std::round(window->state.height * window->scale);
            wl_egl_window_resize(window->egl_window.get(), buf_w, buf_h, 0, 0);
        }
        if(window->viewport) {
            wp_viewport_set_destination(window->viewport.get(),
                window->state.width, window->state.height);
        }
        window->resize(window->state.width, window->state.height);
    }

    xdg_surface_ack_configure(window->xdg_surface.get(), serial);

    if(!window->configured) {
        window->configured = true;
        if (!window->egl_window) {
            uint32_t buf_w = std::round(window->state.width * window->scale);
            uint32_t buf_h = std::round(window->state.height * window->scale);
            window->egl_window.reset(wl_egl_window_create(window->wl_surface.get(), buf_w, buf_h));
        }
        if(window->viewport) {
            wp_viewport_set_destination(window->viewport.get(),
                window->state.width, window->state.height);
        }
        window->frame_cb = wl_surface_frame(window->wl_surface.get());
        wl_callback_add_listener(window->frame_cb, &wl_surface_frame_list, window);
        window->frame(0);
    }
}

const struct xdg_surface_listener xdg_surface_list = {
    .configure = xdg_surface_configure
};

void xdg_toplevel_configure(void* data, xdg_toplevel* toplevel,
                            int32_t width, int32_t height, wl_array *states) {
    TRACE_FUNC();

    Window* window = static_cast<Window*>(data);

    if(width != 0)
        window->pending_state.width = width;
    if(height != 0)
        window->pending_state.height = height;
}

void xdg_toplevel_close(void* data, xdg_toplevel* toplevel) {
    Window* window = static_cast<Window*>(data);

    window->close();
}

const struct xdg_toplevel_listener xdg_toplevel_list = {
    .configure = xdg_toplevel_configure,
    .close = xdg_toplevel_close,
    .configure_bounds = [](auto, auto, auto, auto) {},
    .wm_capabilities = [](auto, auto, auto) {}
};

void wp_fractional_scale_preferred_scale(void* data,
                                         wp_fractional_scale_v1* wp_fractional_scale_v1,
                                         uint32_t scale) {
    Window* window = static_cast<Window*>(data);
    window->scale = scale / 120.0f;

    if(window->egl_window) {
        uint32_t buf_w = std::round(window->state.width * window->scale);
        uint32_t buf_h = std::round(window->state.height * window->scale);
        wl_egl_window_resize(window->egl_window.get(), buf_w, buf_h, 0, 0);
    }

    if(window->viewport) {
        wp_viewport_set_destination(window->viewport.get(),
            window->state.width, window->state.height);
    }
}

const struct wp_fractional_scale_v1_listener fractional_scale_list = {
    .preferred_scale = wp_fractional_scale_preferred_scale
};

Window::Window(Backend& backend_, uint32_t width, uint32_t height)
    : wl_surface(nullptr, &wl_surface_destroy),
      xdg_surface(nullptr, &xdg_surface_destroy),
      xdg_toplevel(nullptr, &xdg_toplevel_destroy),
      egl_window(nullptr, &wl_egl_window_destroy),
      backend(backend_) {
    TRACE_FUNC();
    state.width = width;
    state.height = height;
    pending_state = state;

    wl_surface.reset(wl_compositor_create_surface(backend.compositor()));
    if(!wl_surface)
        dwhbll::debug::panic("Failed to create wl_surface");

    xdg_surface.reset(xdg_wm_base_get_xdg_surface(backend.xdg_wm(), wl_surface.get()));
    if(!xdg_surface)
        dwhbll::debug::panic("Failed to create xdg_surface");
    xdg_surface_add_listener(xdg_surface.get(), &xdg_surface_list, this);

    xdg_toplevel.reset(xdg_surface_get_toplevel(xdg_surface.get()));
    if(!xdg_toplevel)
        dwhbll::debug::panic("Failed to create xdg_toplevel");
    xdg_toplevel_add_listener(xdg_toplevel.get(), &xdg_toplevel_list, this);

    if(auto* mgr = backend.fractional_scale_mgr()) {
        fractional_scale.reset(
            wp_fractional_scale_manager_v1_get_fractional_scale(mgr, wl_surface.get()));
        wp_fractional_scale_v1_add_listener(fractional_scale.get(),
            &fractional_scale_list, this);
    }

    if(auto* vp = backend.viewporter())
        viewport.reset(wp_viewporter_get_viewport(vp, wl_surface.get()));

    backend.windows[wl_surface.get()] = this;

    wl_surface_commit(wl_surface.get());
}

Window::~Window() {
    backend.windows.erase(wl_surface.get());
    if(frame_cb)
        wl_callback_destroy(frame_cb);
}

void Window::show() {
    if (!egl_window) {
        uint32_t buf_w = std::round(state.width * scale);
        uint32_t buf_h = std::round(state.height * scale);
        egl_window.reset(wl_egl_window_create(wl_surface.get(), buf_w, buf_h));
        if(viewport) {
            wp_viewport_set_destination(viewport.get(), state.width, state.height);
        }
    }

    wl_surface_commit(wl_surface.get());
}

} // namespace agt::wl
