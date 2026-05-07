#include <agt/ui/element.hpp>
#include <agt/ui/ui.hpp>

#include <dwhbll/console/Logging.h>

namespace agt::ui {

void UIRoot::update(uint32_t dt) {
    callback(dt);
}

void UIRoot::compute_layout() {
    layout_ctx.begin_layout();
    generator(layout_ctx);
    layout_ctx.end_layout(data.text_render);
}

draw::DrawCtx& UIRoot::draw() {
    draw_ctx.cmds.clear();
    draw_ctx.indices.clear();
    draw_ctx.vertices.clear();

    layout_ctx.draw(data);
    return draw_ctx;
}

void UIRoot::set_size(uint32_t width, uint32_t height) {
    layout_ctx.width = width;
    layout_ctx.height = height;
    draw_ctx.update_size({width, height});
}

void UIRoot::on_mouse_down(input::MouseButton b) {
    if (auto found = layout_ctx.find_element_at(last_mouse_pos.x, last_mouse_pos.y)) {
        focused_element = found;
        if (found->on_mouse_down) {
            found->on_mouse_down(b);
            pressed_element = found;
        }
    } else {
        focused_element = nullptr;
    }
}

void UIRoot::on_mouse_up(input::MouseButton b) {
    if (pressed_element) {
        if (pressed_element->on_mouse_up) {
            pressed_element->on_mouse_up(b);
        }
        pressed_element = nullptr;
    }
}

void UIRoot::on_mouse_move(input::MouseMotion m) {
    last_mouse_pos = m.pos;
    if (auto found = layout_ctx.find_element_at(last_mouse_pos.x, last_mouse_pos.y)) {
        if (found->on_mouse_move) {
            found->on_mouse_move(m);
        }
    }
}

void UIRoot::on_key_down(input::KeyEvent k) {
    bool exclusive = false;
    if (focused_element) {
        if (focused_element->on_key_down) {
            focused_element->on_key_down(k);
        }
        exclusive = focused_element->grabs_keyboard;
    }

    if (!exclusive && global_on_key_down) {
        global_on_key_down(k);
    }
}

void UIRoot::on_key_up(input::KeyEvent k) {
    bool exclusive = false;
    if (focused_element) {
        if (focused_element->on_key_up) {
            focused_element->on_key_up(k);
        }
        exclusive = focused_element->grabs_keyboard;
    }

    if (!exclusive && global_on_key_up) {
        global_on_key_up(k);
    }
}

void UIRoot::on_text(const std::string& t) {
    bool exclusive = false;
    if (focused_element) {
        if (focused_element->on_text) {
            focused_element->on_text(t);
        }
        exclusive = focused_element->grabs_keyboard;
    }

    if (!exclusive && global_on_text) {
        global_on_text(t);
    }
}

} // namespace agt::ui
