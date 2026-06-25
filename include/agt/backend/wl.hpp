#pragma once

#include <agt/backend/backend.hpp>

#include <wayland-client-protocol.h>
#include <wayland-egl-core.h>
#include <xdg-shell-client-protocol.h>
#include <fractional-scale-v1-client-protocol.h>
#include <viewporter-client-protocol.h>

#include <memory>
#include <unordered_map>

namespace agt::wl {

struct InputManager;

struct Backend : public backend::Backend {
public:
    Backend(utils::EventLoop& el);
    ~Backend();

    // void push_input(input::InputEvent event) override { events.push(event); }
    // std::optional<input::InputEvent> pop_input() override;

    void* native_display() override { return wl_display.get(); };
    struct wl_registry* registry() { return wl_registry.get(); };
    struct wl_compositor* compositor() { return wl_compositor.get(); };
    struct xdg_wm_base* xdg_wm() { return xdg_wm_base.get(); };
    struct wp_fractional_scale_manager_v1* fractional_scale_mgr() { return fractional_scale_manager.get(); };
    struct wp_viewporter* viewporter() { return wp_viewporter.get(); };

    backend::WindowPtr create_window(uint32_t width, uint32_t height,
                                    std::string title = "") override;

    utils::EventLoop& event_loop() { return el; }

    std::unordered_map<struct wl_surface*, struct Window*> windows;
    std::unique_ptr<InputManager> input_manager;

private:
    friend void wl_registry_global(void *data, wl_registry *registry, uint32_t name,
                                   const char *interface, uint32_t version);

    utils::EventLoop& el;

    // std::queue<input::InputEvent> events;

    std::unique_ptr<::wl_display, decltype(&wl_display_disconnect)> wl_display;
    std::unique_ptr<::wl_registry, decltype(&wl_registry_destroy)> wl_registry;

    std::unique_ptr<::wl_compositor, decltype(&wl_compositor_destroy)> wl_compositor;
    std::unique_ptr<::xdg_wm_base, decltype(&xdg_wm_base_destroy)> xdg_wm_base;
    std::unique_ptr<::wp_fractional_scale_manager_v1, decltype(&wp_fractional_scale_manager_v1_destroy)> fractional_scale_manager{nullptr, &wp_fractional_scale_manager_v1_destroy};
    std::unique_ptr<::wp_viewporter, decltype(&wp_viewporter_destroy)> wp_viewporter{nullptr, &wp_viewporter_destroy};
};

struct Window : public backend::Window {
public:
    backend::WindowState pending_state;

    std::unique_ptr<::wl_surface, decltype(&wl_surface_destroy)> wl_surface;
    std::unique_ptr<::xdg_surface, decltype(&xdg_surface_destroy)> xdg_surface;
    std::unique_ptr<::xdg_toplevel, decltype(&xdg_toplevel_destroy)> xdg_toplevel;

    Window(Backend& display, uint32_t width, uint32_t height);
    ~Window();

    bool is_ready() const override { return configured; };
    void* native_surface() override { return egl_window.get(); };

    void show() override;

private:
    friend void wl_surface_frame(void* data, wl_callback* cb, uint32_t time);
    friend void xdg_surface_configure(void* data, struct xdg_surface* surface, uint32_t serial);
    friend void xdg_toplevel_configure(void* data, struct xdg_toplevel* toplevel, int32_t width,
                                       int32_t height, wl_array *states);
    friend void wp_fractional_scale_preferred_scale(void* data, struct wp_fractional_scale_v1*,
                                                    uint32_t scale);

    Backend& backend;
    wl_callback* frame_cb = nullptr;
    std::unique_ptr<wl_egl_window, decltype(&wl_egl_window_destroy)> egl_window;
    std::unique_ptr<::wp_fractional_scale_v1, decltype(&wp_fractional_scale_v1_destroy)> fractional_scale{nullptr, &wp_fractional_scale_v1_destroy};
    std::unique_ptr<::wp_viewport, decltype(&wp_viewport_destroy)> viewport{nullptr, &wp_viewport_destroy};

    uint64_t last_frame_time = 0;
    bool configured = false;
};

}
