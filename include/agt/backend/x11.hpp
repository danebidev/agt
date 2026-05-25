#pragma once

#include <agt/backend/backend.hpp>

#include <X11/Xlib.h>

namespace agt::x11 {

// The X11 backend is mainly for testing, just because
// it's faster to write than a proper wayland backend
struct Backend : public backend::Backend {
    Backend(utils::EventLoop& el);

    void* native_display() override { return dpy; };
    int screen() { return scr; };

    backend::WindowPtr create_window(uint32_t width, uint32_t height,
                                     std::string title = "") override;

    void drain_events();

    utils::Signal<XExposeEvent> expose;
    utils::Signal<XKeyPressedEvent> key_pressed;

private:
    input::Keyboard keyboard;
    std::unordered_map<::Window, backend::Window*> windows;

    ::Display *dpy;
    int scr;
    int xkb_event_base = 0;

    ::Atom wm_delete_window = 0;

    friend struct Window;
    void register_window(::Window xid, backend::Window* win);
    void unregister_window(::Window xid);
};

struct Window : public backend::Window {
    Window(Backend& backend, uint32_t width, uint32_t height, std::string title);

    bool is_ready() const override { return handle_valid; };
    void* native_surface() override { return (void*)win; };

    void show() override;

    void handle_event(const XEvent& ev);

private:
    Backend&  backend;
    ::Display* dpy;
    ::Window win;
    ::Atom wm_delete;

    friend Backend;
    bool handle_valid = false;
    bool mapped = false;
    uint64_t last_frame_ms = 0;
    uint32_t frame_interval_ms = 16;
};

}; // namespace agt::x11
