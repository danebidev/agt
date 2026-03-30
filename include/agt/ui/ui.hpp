#pragma once

#include <agt/input/input.hpp>
#include <agt/ui/draw.hpp>
#include <agt/utils.hpp>

#include <glm/ext/vector_uint2.hpp>

namespace agt::ui {

struct constraints {
    uint32_t min_w, max_w;
    uint32_t min_h, max_h;
};

// Will get passed to all elements during layout and drawing
struct Data {
    draw::DrawCtx& draw_ctx;
    struct TextRendering& text_render;
};

struct Node;

struct UIRoot {
    Node& node;
    Data data;
    glm::vec3 bg_color;
    size s;
    draw::DrawCtx draw_ctx;

    Node* pressed_node = nullptr;
    glm::uvec2 last_mouse_pos = {0, 0};

    UIRoot(Node& n, glm::vec3 bg, size s_, TextRendering& text)
        : node(n),
          data(draw_ctx, text),
          bg_color(bg),
          s(s_),
          draw_ctx(s) {}

    void compute_layout();
    draw::DrawCtx& draw();
    void set_size(uint32_t width, uint32_t height);
    void bind_input(input::Input& input);
};

}
