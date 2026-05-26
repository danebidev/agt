#pragma once

#include <agt/backend/wl.hpp>

#include <wayland-client-protocol.h>
#include <cursor-shape-v1-client-protocol.h>
#include <xkbcommon/xkbcommon.h>
#include <agt/input/input.hpp>

namespace agt::wl {

struct Window;
struct InputManager;

struct PointerState {
    enum class Mask : uint32_t {
        ENTER = 1 << 0,
        LEAVE = 1 << 1,
        MOTION = 1 << 2,
        BUTTON = 1 << 3,
        AXIS = 1 << 4,
        AXIS_SOURCE = 1 << 5,
        AXIS_STOP = 1 << 6,
        AXIS_V120 = 1 << 7,
    };

    uint32_t events;
    uint32_t serial;
    uint32_t enter_serial;
    uint32_t button, button_state;
    uint32_t time;

    wl_surface *enter_surface, *leave_surface;
    double x, y;

    struct {
        bool valid;
        double value;
        int32_t v120;
    } axes[2];

    uint32_t axis_source;

    void reset() {
        events = 0;
        axes[0].valid = false;
        axes[1].valid = false;
        axes[0].v120 = 0;
        axes[1].v120 = 0;
    }
};

struct Pointer {
    friend void wl_pointer_enter(void* data, wl_pointer* wl_pointer, uint32_t serial,
                                 wl_surface* surface, wl_fixed_t x, wl_fixed_t y);
    friend void wl_pointer_leave(void* data, wl_pointer* wl_pointer, uint32_t serial,
                                 wl_surface* surface);
    friend void wl_pointer_motion(void* data, wl_pointer* pointer, uint32_t serial, 
                                  wl_fixed_t x, wl_fixed_t y);
    friend void wl_pointer_button(void* data, wl_pointer* wl_pointer, uint32_t serial, 
                                  uint32_t time, uint32_t button, uint32_t state);
    friend void wl_pointer_axis(void* data, wl_pointer* wl_pointer, uint32_t time,
                                uint32_t axis, wl_fixed_t value);
    friend void wl_pointer_axis_v120(void* data, wl_pointer* wl_pointer, uint32_t axis, int32_t value);
    friend void wl_pointer_frame(void* data, wl_pointer* wl_pointer);

private:
    InputManager& input;
    std::unique_ptr<wl_pointer, decltype(&wl_pointer_release)> pointer;

    std::unique_ptr<wp_cursor_shape_device_v1, 
                    decltype(&wp_cursor_shape_device_v1_destroy)> cursor_shape_pointer;

    PointerState ptr_state = {0};

public:
    Pointer(InputManager& input, wl_pointer* pointer);
};

struct Keyboard {
    friend InputManager;
    friend void wl_keyboard_keymap(void* data, wl_keyboard* wl_keyboard, uint32_t format,
                                   int fd, uint32_t size);
    friend void wl_keyboard_enter(void* data, wl_keyboard* keyboard, uint32_t serial,
                                  wl_surface* surface, wl_array* keys);
    friend void wl_keyboard_leave(void* data, wl_keyboard* keyboard, uint32_t serial,
                                  wl_surface* surface);
    friend void wl_keyboard_key(void* data, wl_keyboard* keyboard, uint32_t serial,
                                uint32_t time, uint32_t key, uint32_t state);
    friend void wl_keyboard_repeat_info(void* data, wl_keyboard* keyboard, int rate, int delay);

private:
    InputManager& input;
    std::unique_ptr<wl_keyboard, decltype(&wl_keyboard_release)> keyboard;
    agt::input::Keyboard xkb_kb;

public:
    Keyboard(InputManager& input, wl_keyboard* keyboard);
};

struct InputManager {
    friend Keyboard;
    friend Pointer;
    friend void wl_seat_capabilities(void* data, wl_seat* seat, uint32_t cap);

private:
    Backend& backend;
    std::unique_ptr<wl_seat, decltype(&wl_seat_release)> seat;
    std::unique_ptr<Pointer> pointer;
    std::unique_ptr<Keyboard> keyboard;

    std::unique_ptr<wp_cursor_shape_manager_v1, 
                    decltype(&wp_cursor_shape_manager_v1_destroy)> cursor_shape;

    Window* pointer_focus = nullptr;
    Window* keyboard_focus = nullptr;

    int repeat_timer_fd = -1;
    int32_t repeat_rate = 0, repeat_delay = 0;
    uint32_t last_key = 0;
    uint32_t last_time = 0;

public:
    InputManager(Backend& backend);
    ~InputManager();

    void handle_global(const std::string& interface, uint32_t name, uint32_t version);

    void ptr_enter(uint32_t serial, wl_surface* surface);
    void ptr_leave(uint32_t serial, wl_surface* surface);
    void ptr_motion(uint32_t time, double x, double y);
    void ptr_button(uint32_t serial, uint32_t time, uint32_t button, uint32_t state);
    void ptr_axis(uint32_t time, int32_t hscroll, int32_t vscroll);

    void kb_enter(uint32_t serial, wl_surface* surface);
    void kb_leave(uint32_t serial, wl_surface* surface);
    void kb_key(uint32_t serial, uint32_t time, uint32_t key, uint32_t state);
    void kb_repeat_info(int32_t rate, int32_t delay);

    void stop_repeat();
    void start_repeat(uint32_t key, uint32_t time);
};

} // namespace agt::wl
