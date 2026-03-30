#pragma once

#include <agt/ui/ui.hpp>

namespace agt::ui {

struct Rectangle {
    size preferred;
    glm::vec3 color;

    Rectangle(uint32_t width, uint32_t height, glm::vec3 color_) 
        : preferred({ width, height }), color(color_) {};

    Rectangle(size s, glm::vec3 color_) : preferred(s), color(color_) {}

    size measure(constraints, Data&) {
        return preferred;
    }
    void layout(rect, Data&) {}

    void draw(rect r, Data& data) {
        data.draw_ctx.add_rect_fill({ r.x, r.y, r.z }, { r.w, r.h }, color);
    }
};

}
