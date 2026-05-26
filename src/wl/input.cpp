#include <agt/backend/wl-input.hpp>

#include <cstring>
#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>

#include <sys/mman.h>
#include <sys/timerfd.h>
#include <unistd.h>
#include <linux/input-event-codes.h>

using namespace dwhbll::console;
using namespace agt::input;

namespace agt::wl {

void wl_pointer_enter(void* data, wl_pointer* wl_pointer, uint32_t serial, wl_surface* surface, 
                      wl_fixed_t x, wl_fixed_t y) {
    Pointer* pointer = static_cast<Pointer*>(data);

    if (pointer->cursor_shape_pointer)
        wp_cursor_shape_device_v1_set_shape(pointer->cursor_shape_pointer.get(),
                                            serial,
                                            WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_DEFAULT);

    pointer->input.ptr_enter(serial, surface);
    pointer->input.ptr_motion(0, wl_fixed_to_double(x), wl_fixed_to_double(y));
}

void wl_pointer_leave(void* data, wl_pointer* wl_pointer, uint32_t serial, wl_surface* surface) {
    Pointer* pointer = static_cast<Pointer*>(data);
    pointer->input.ptr_leave(serial, surface);
}

void wl_pointer_motion(void* data, wl_pointer* wl_pointer, uint32_t serial, 
                       wl_fixed_t x, wl_fixed_t y) {
    Pointer* pointer = static_cast<Pointer*>(data);
    pointer->ptr_state.events |= (uint32_t)PointerState::Mask::MOTION;
    pointer->ptr_state.x = wl_fixed_to_double(x);
    pointer->ptr_state.y = wl_fixed_to_double(y);
}

void wl_pointer_button(void* data, wl_pointer* wl_pointer, uint32_t serial, 
                       uint32_t time, uint32_t button, uint32_t state) {
    Pointer* pointer = static_cast<Pointer*>(data);
    pointer->input.ptr_button(serial, time, button, state);
}

void wl_pointer_axis(void* data, wl_pointer* wl_pointer, uint32_t time,
                     uint32_t axis, wl_fixed_t value) {
    Pointer* pointer = static_cast<Pointer*>(data);
    pointer->ptr_state.events |= (uint32_t)PointerState::Mask::AXIS;
    pointer->ptr_state.axes[axis].valid = true;
    pointer->ptr_state.axes[axis].value += wl_fixed_to_double(value);
    pointer->ptr_state.time = time;
}

void wl_pointer_axis_v120(void* data, wl_pointer* wl_pointer, uint32_t axis, int32_t value) {
    Pointer* pointer = static_cast<Pointer*>(data);
    pointer->ptr_state.events |= (uint32_t)PointerState::Mask::AXIS_V120;
    pointer->ptr_state.axes[axis].valid = true;
    pointer->ptr_state.axes[axis].v120 += value;
}

void wl_pointer_frame(void* data, wl_pointer* wl_pointer) {
    Pointer* pointer = static_cast<Pointer*>(data);

    if (pointer->ptr_state.events & (uint32_t)PointerState::Mask::MOTION)
        pointer->input.ptr_motion(pointer->ptr_state.time, pointer->ptr_state.x,
                                  pointer->ptr_state.y);

    if (pointer->ptr_state.events & (uint32_t)PointerState::Mask::AXIS_V120) {
        for (int i = 0; i < 2; i++) {
            if (!pointer->ptr_state.axes[i].valid)
                continue;

            while (pointer->ptr_state.axes[i].v120 >= 120) {
                if (i == WL_POINTER_AXIS_VERTICAL_SCROLL)
                    pointer->input.ptr_axis(0, 0, 1);
                else
                    pointer->input.ptr_axis(0, 1, 0);
                pointer->ptr_state.axes[i].v120 -= 120;
            }
            while (pointer->ptr_state.axes[i].v120 <= -120) {
                if (i == WL_POINTER_AXIS_VERTICAL_SCROLL)
                    pointer->input.ptr_axis(0, 0, -1);
                else
                    pointer->input.ptr_axis(0, -1, 0);
                pointer->ptr_state.axes[i].v120 += 120;
            }
        }
    } else if (pointer->ptr_state.events & (uint32_t)PointerState::Mask::AXIS) {
        for (int i = 0; i < 2; i++) {
            if (!pointer->ptr_state.axes[i].valid)
                continue;

            double val = pointer->ptr_state.axes[i].value;
            // idk if dividing by 10 is actually correct here lmao
            // I just copied it from some other wayland clients
            if (i == WL_POINTER_AXIS_VERTICAL_SCROLL)
                pointer->input.ptr_axis(0, 0, (int)val / 10);
            else
                pointer->input.ptr_axis(0, (int)val / 10, 0);
            pointer->ptr_state.axes[i].value = 0;
        }
    }

    pointer->ptr_state.reset();
}

const struct wl_pointer_listener wl_pointer_list = {
    .enter = wl_pointer_enter,
    .leave = wl_pointer_leave,
    .motion = wl_pointer_motion,
    .button = wl_pointer_button,
    .axis = wl_pointer_axis,
    .frame = wl_pointer_frame,
    .axis_source = [](void*, wl_pointer*, uint32_t) {},
    .axis_stop = [](void*, wl_pointer*, uint32_t, uint32_t) {},
    .axis_value120 = wl_pointer_axis_v120,
};

void wl_keyboard_keymap(void* data, wl_keyboard* wl_keyboard, uint32_t format,
                        int fd, uint32_t size) {
    Keyboard* keyboard = static_cast<Keyboard*>(data);
    ASSERT(format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1);
    char* addr = (char*)mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
    if(addr == MAP_FAILED) {
        close(fd);
        dwhbll::debug::panic("mmap: {}", strerror(errno));
        return;
    }
    std::string s(addr, size);
    keyboard->xkb_kb.setKeymapFromString(s);
    munmap(addr, size);
    close(fd);
}

void wl_keyboard_enter(void* data, wl_keyboard* wl_keyboard, uint32_t serial,
                       wl_surface* surface, wl_array* keys) {
    Keyboard* keyboard = static_cast<Keyboard*>(data);
    keyboard->input.kb_enter(serial, surface);
}

void wl_keyboard_leave(void* data, wl_keyboard* wl_keyboard, uint32_t serial,
                        wl_surface* surface) {
    Keyboard* keyboard = static_cast<Keyboard*>(data);
    keyboard->input.kb_leave(serial, surface);
}

void wl_keyboard_key(void* data, wl_keyboard* wl_keyboard, uint32_t serial,
                        uint32_t time, uint32_t key, uint32_t state) {
    Keyboard* keyboard = static_cast<Keyboard*>(data);
    keyboard->input.kb_key(serial, time, key, state);
}

void wl_keyboard_repeat_info(void* data, wl_keyboard* wl_keyboard, int rate, int delay) {
    Keyboard* keyboard = static_cast<Keyboard*>(data);
    keyboard->input.kb_repeat_info(rate, delay);
}

const struct wl_keyboard_listener wl_keyboard_list = {
    .keymap = wl_keyboard_keymap,
    .enter = wl_keyboard_enter,
    .leave = wl_keyboard_leave,
    .key = wl_keyboard_key,
    .modifiers = [](void*, wl_keyboard*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) {},
    .repeat_info = wl_keyboard_repeat_info,
};

Pointer::Pointer(InputManager& input_, wl_pointer* pointer_) 
        : input(input_),
          pointer(pointer_, &wl_pointer_release),
          cursor_shape_pointer(nullptr, wp_cursor_shape_device_v1_destroy) {
    if (input.cursor_shape)
        cursor_shape_pointer.reset(wp_cursor_shape_manager_v1_get_pointer(input.cursor_shape.get(),
                                                                          pointer.get()));
    wl_pointer_add_listener(pointer.get(), &wl_pointer_list, this);
}

Keyboard::Keyboard(InputManager& input_, wl_keyboard* keyboard_) 
    : input(input_),
      keyboard(keyboard_, &wl_keyboard_release) {
    wl_keyboard_add_listener(keyboard.get(), &wl_keyboard_list, this);
}

void wl_seat_capabilities(void* data, wl_seat* wl_seat, uint32_t cap) {
    InputManager* input = static_cast<InputManager*>(data);
    bool has_ptr = cap & WL_SEAT_CAPABILITY_POINTER;
    bool has_kb = cap & WL_SEAT_CAPABILITY_KEYBOARD;

    if (has_ptr && !input->pointer)
        input->pointer = std::make_unique<Pointer>(*input, wl_seat_get_pointer(wl_seat));
    else if (!has_ptr && input->pointer)
        input->pointer.reset();

    if (has_kb && !input->keyboard)
        input->keyboard = std::make_unique<Keyboard>(*input, wl_seat_get_keyboard(wl_seat));
    else if (!has_kb && input->keyboard)
        input->keyboard.reset();
}

const struct wl_seat_listener wl_seat_list = {
    .capabilities = wl_seat_capabilities,
    .name = [](void*, wl_seat*, const char*) {}
};

InputManager::InputManager(Backend& backend_)
    : backend(backend_),
      seat(nullptr, &wl_seat_release),
      cursor_shape(nullptr, &wp_cursor_shape_manager_v1_destroy) {
    repeat_timer_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    backend.event_loop().add(repeat_timer_fd, EPOLLIN, [this](uint32_t) {
        uint64_t expirations;
        if (read(repeat_timer_fd, &expirations, sizeof(expirations)) < 0)
            return;

        if (keyboard_focus && last_key != 0 && keyboard)
            keyboard->xkb_kb.feedKey(last_key + 8, true, keyboard_focus->input);
    });
}

InputManager::~InputManager() {
    if (repeat_timer_fd != -1) {
        backend.event_loop().remove(repeat_timer_fd);
        close(repeat_timer_fd);
    }
}

void InputManager::handle_global(const std::string& interface, uint32_t name, uint32_t version) {
    if(interface == wl_seat_interface.name) {
        seat.reset((wl_seat*) wl_registry_bind(backend.registry(), name, &wl_seat_interface, 8));
        wl_seat_add_listener(seat.get(), &wl_seat_list, this);
    } else if(interface == wp_cursor_shape_manager_v1_interface.name) {
        cursor_shape.reset((wp_cursor_shape_manager_v1*) wl_registry_bind(backend.registry(),
                    name, &wp_cursor_shape_manager_v1_interface, 1));
    }
}

void InputManager::ptr_enter(uint32_t serial, wl_surface* surface) {
    auto it = backend.windows.find(surface);
    if (it != backend.windows.end())
        pointer_focus = it->second;
}

void InputManager::ptr_leave(uint32_t serial, wl_surface* surface) {
    if (pointer_focus && pointer_focus->wl_surface.get() == surface)
        pointer_focus = nullptr;
}

void InputManager::ptr_motion(uint32_t time, double x, double y) {
    if (pointer_focus)
        pointer_focus->input.mouse_move({time, {static_cast<uint32_t>(x),
                                                static_cast<uint32_t>(y)}});
}

void InputManager::ptr_button(uint32_t serial, uint32_t time, uint32_t button, uint32_t state) {
    if (pointer_focus) {
        MouseButton b = MouseButton::LEFT;
        if (button == BTN_LEFT)
            b = MouseButton::LEFT;
        else if (button == BTN_RIGHT)
            b = MouseButton::RIGHT;
        else if (button == BTN_MIDDLE)
            b = MouseButton::MIDDLE;

        if (state == WL_POINTER_BUTTON_STATE_PRESSED)
            pointer_focus->input.mouse_down(b);
        else
            pointer_focus->input.mouse_up(b);
    }
}

void InputManager::ptr_axis(uint32_t time, int32_t hscroll, int32_t vscroll) {
    if (pointer_focus) {
        if (vscroll < 0) {
            pointer_focus->input.mouse_down(MouseButton::SCROLL_UP);
            pointer_focus->input.mouse_up(MouseButton::SCROLL_UP);
        } else if (vscroll > 0) {
            pointer_focus->input.mouse_down(MouseButton::SCROLL_DOWN);
            pointer_focus->input.mouse_up(MouseButton::SCROLL_DOWN);
        }

        if (hscroll < 0) {
            pointer_focus->input.mouse_down(MouseButton::SCROLL_LEFT);
            pointer_focus->input.mouse_up(MouseButton::SCROLL_LEFT);
        } else if (hscroll > 0) {
            pointer_focus->input.mouse_down(MouseButton::SCROLL_RIGHT);
            pointer_focus->input.mouse_up(MouseButton::SCROLL_RIGHT);
        }
    }
}

void InputManager::kb_enter(uint32_t serial, wl_surface* surface) {
    auto it = backend.windows.find(surface);
    if (it != backend.windows.end())
        keyboard_focus = it->second;
}

void InputManager::kb_leave(uint32_t serial, wl_surface* surface) {
    if (keyboard_focus && keyboard_focus->wl_surface.get() == surface) {
        stop_repeat();
        keyboard_focus = nullptr;
    }
}

void InputManager::kb_key(uint32_t serial, uint32_t time, uint32_t key, uint32_t state) {
    if (keyboard_focus && keyboard) {
        keyboard->xkb_kb.feedKey(key + 8, state == WL_KEYBOARD_KEY_STATE_PRESSED,
                                 keyboard_focus->input);

        if (state == WL_KEYBOARD_KEY_STATE_PRESSED)
            start_repeat(key, time);
        else if (key == last_key)
            stop_repeat();
    }
}

void InputManager::kb_repeat_info(int32_t rate, int32_t delay) {
    repeat_rate = rate;
    repeat_delay = delay;
}

void InputManager::stop_repeat() {
    last_key = 0;
    struct itimerspec ts = {};
    timerfd_settime(repeat_timer_fd, 0, &ts, NULL);
}

void InputManager::start_repeat(uint32_t key, uint32_t time) {
    last_key = key;
    last_time = time;

    if (repeat_rate <= 0)
        return;

    struct itimerspec ts = {};
    ts.it_value.tv_sec = repeat_delay / 1000;
    ts.it_value.tv_nsec = (repeat_delay % 1000) * 1000000;
    ts.it_interval.tv_sec = 0;
    ts.it_interval.tv_nsec = 1000000000 / repeat_rate;

    timerfd_settime(repeat_timer_fd, 0, &ts, NULL);
}

} // namespace agt::wl
