#pragma once

#include <cstdint>

#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_uint2.hpp>

namespace agt {

struct Size {
    uint32_t width = 0;
    uint32_t height = 0;

    friend Size operator+(Size lhs, const Size &rhs) {
        lhs.width += rhs.width;
        lhs.height += rhs.height;
        return lhs;
    }

    friend Size operator-(Size lhs, const Size &rhs) {
        lhs.width -= rhs.width;
        lhs.height -= rhs.height;
        return lhs;
    }

    operator glm::vec2() const {
        return { width, height };
    }
};

struct rect {
    uint32_t x, y;
    // `z` is for depth testing later during rendering
    uint32_t z;
    uint32_t w, h;

    rect() = default;
    rect(uint32_t x_, uint32_t y_, uint32_t z_, Size s)
        : x(x_), y(y_), z(z_), w(s.width), h(s.height) {}
    rect(uint32_t x_, uint32_t y_, uint32_t z_, uint32_t w_, uint32_t h_)
        : x(x_), y(y_), z(z_), w(w_), h(h_) {}

    bool contains(glm::uvec2 p) const {
        return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h;
    }
};

// TODO: find a better name for this :xdd:
struct lil_rect {
    int x, y, w, h;

    bool operator==(const lil_rect& other) const {
        return x == other.x && y == other.y && w == other.w && h == other.h;
    }
    bool operator!=(const lil_rect& other) const { return !(*this == other); }
};

}
