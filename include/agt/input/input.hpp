#pragma once

#include <agt/event.hpp>

#include <glm/vec2.hpp>
#include <xcb/xcb.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-compose.h>

#include <linux/input-event-codes.h>

namespace agt::input {

enum class MouseButton {
    LEFT,
    MIDDLE,
    RIGHT,
    SCROLL_UP,
    SCROLL_DOWN,
    SCROLL_LEFT,
    SCROLL_RIGHT
};

struct MouseMotion {
    uint64_t time;
    glm::uvec2 pos;
};

enum Modifiers {
    SHIFT = 1 << 0,
    CTRL = 1 << 1,
    ALT = 1 << 2,
    SUPER = 1 << 3
};

struct KeyEvent {
    uint32_t keycode; // evdev-style
    xkb_keysym_t keysym; // xkb_keysym_t
    uint32_t modifiers; // bitmask of Modifiers
};

struct Input {
    utils::Signal<KeyEvent> key_down;
    utils::Signal<KeyEvent> key_up;
    utils::Signal<std::string> text;

    utils::Signal<MouseButton> mouse_down;
    utils::Signal<MouseButton> mouse_up;

    utils::Signal<MouseMotion> mouse_move;
};

struct Keyboard {
public:
    Keyboard();
    ~Keyboard();

    void feedKey(uint32_t keycode, bool pressed, Input& input);
    void updateState(void* xkb_event);
    void setKeymapFromString(const std::string& str);
    void setKeymapFromX11(xcb_connection_t* conn);

private:
    xkb_context* ctx = nullptr;
    xkb_keymap* keymap = nullptr;
    xkb_state* state = nullptr;

    xkb_compose_table* compose_table = nullptr;
    xkb_compose_state* compose_state = nullptr;

    uint32_t modifiers = 0;

    void update_modifiers();
};

}
