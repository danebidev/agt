#pragma once

#include <agt/event.hpp>

#include <glm/vec2.hpp>

#include <linux/input-event-codes.h>

namespace agt::input {

enum class MouseButton : int { LEFT = 0, MIDDLE = 1, RIGHT = 2 };

struct MouseMotion {
    uint32_t time;
    glm::uvec2 pos;
};

struct Input {
    // key_down and key_up use the same codes as wayland, meaning
    // button codes as defined in <linux/input-event-codes.h>.
    // Might want to change it to some internal enum at some point in the future.
    utils::Signal<uint32_t> key_down;
    utils::Signal<uint32_t> key_up;

    utils::Signal<MouseButton> mouse_down;
    utils::Signal<MouseButton> mouse_up;

    utils::Signal<MouseMotion> mouse_move;
};

}
