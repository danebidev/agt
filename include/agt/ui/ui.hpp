#pragma once

#include <agt/ui/layout_context.hpp>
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

    KeyCallback global_on_key_down = nullptr;
    KeyCallback global_on_key_up = nullptr;
    TextCallback global_on_text = nullptr;

    glm::uvec2 last_mouse_pos = {0, 0};
    size_t pressed_element_id = 0;
    size_t focused_element_id = 0;
    size_t hovered_element_id = 0;

    UIRoot(LayoutGenerator generator, UpdateCallback callback, glm::vec3 bg, Size s_, FontManager& fonts, backend::Renderer& renderer) :
        generator(generator),
        callback(callback),
        data(draw_ctx, fonts, renderer),
        draw_ctx(s_),
        layout_ctx(LayoutContext(bg, s_)) {}

    void update(uint32_t dt);
    bool compute_layout();
    draw::DrawCtx& draw();
    void set_size(uint32_t width, uint32_t height);
    
    void on_mouse_down(input::MouseButton b);
    void on_mouse_up(input::MouseButton b);
    void on_mouse_move(input::MouseMotion m);

    void on_key_down(input::KeyEvent k);
    void on_key_up(input::KeyEvent k);
    void on_text(const std::string& t);

    bool is_dirty() const { return dirty; }

  private:
    bool dirty = true;
    void bubble_event(size_t id, std::function<bool(Element&)> callback);
};

} // namespace agt::ui
