#pragma once

#include "agt/ui/layout_context.hpp"
#include <agt/input/input.hpp>
#include <agt/ui/draw.hpp>
#include <agt/utils.hpp>

#include <glm/ext/vector_uint2.hpp>

namespace agt::ui {

typedef std::function<void(LayoutContext&)> LayoutGenerator;
typedef std::function<void(uint32_t)> UpdateCallback;

struct UIRoot {
    LayoutContext layout_ctx;
    LayoutGenerator generator;
    UpdateCallback callback;
    Data data;
    draw::DrawCtx draw_ctx;

    glm::uvec2 last_mouse_pos = {0, 0};

    UIRoot(LayoutGenerator generator, UpdateCallback callback, glm::vec3 bg, Size s_, TextRendering& text) :
        generator(generator),
        callback(callback),
        data(draw_ctx, text),
        draw_ctx(s_),
        layout_ctx(LayoutContext(bg, s_)) {}

    void update(uint32_t dt);
    void compute_layout();
    draw::DrawCtx& draw();
    void set_size(uint32_t width, uint32_t height);
    void bind_input(input::Input& input);
};

} // namespace agt::ui
