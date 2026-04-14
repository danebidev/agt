#pragma once

#include "agt/ui/layout_context.hpp"
#include <agt/input/input.hpp>
#include <agt/ui/draw.hpp>
#include <agt/utils.hpp>

#include <glm/ext/vector_uint2.hpp>

namespace agt::ui {

typedef std::function<void(LayoutContext&)> LayoutGenerator;

struct UIRoot {
    LayoutContext layout_ctx;
    LayoutGenerator generator;
    Data data;
    draw::DrawCtx draw_ctx;

    glm::uvec2 last_mouse_pos = {0, 0};

    UIRoot(LayoutGenerator generator, glm::vec3 bg, Size s_, TextRendering& text) :
        generator(generator),
        data(draw_ctx, text),
        draw_ctx(s_),
        layout_ctx(LayoutContext(bg, s_)) {}

    void compute_layout();
    draw::DrawCtx& draw();
    void set_size(uint32_t width, uint32_t height);
    void bind_input(input::Input& input);
};

} // namespace agt::ui
