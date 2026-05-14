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
    auto current = layout_ctx.find_element_at(last_mouse_pos.x, last_mouse_pos.y);
    focused_element = current;

    while (current) {
        if (current->on_mouse_down) {
            current->on_mouse_down(b);
            pressed_element = current;
            break;
        }

        if (current->id == 0)
            break;
        current = layout_ctx.get_element(current->parent_id);
    }
}

void UIRoot::on_mouse_up(input::MouseButton b) {
    auto current = pressed_element;
    while (current) {
        if (current->on_mouse_up) {
            current->on_mouse_up(b);
            break;
        }

        if (current->id == 0)
            break;
        current = layout_ctx.get_element(current->parent_id);
    }
    pressed_element = nullptr;
}

void UIRoot::on_mouse_move(input::MouseMotion m) {
    last_mouse_pos = m.pos;
    auto current = layout_ctx.find_element_at(last_mouse_pos.x, last_mouse_pos.y);
    while (current) {
        if (current->on_mouse_move) {
            current->on_mouse_move(m);
            break;
        }

        if (current->id == 0)
            break;
        current = layout_ctx.get_element(current->parent_id);
    }
}

void UIRoot::on_key_down(input::KeyEvent k) {
    bool exclusive = false;
    auto current = focused_element;
    while (current) {
        if (current->on_key_down) {
            current->on_key_down(k);
            exclusive = current->grabs_keyboard;
            break;
        }

        if (current->id == 0)
            break;
        current = layout_ctx.get_element(current->parent_id);
    }

    if (!exclusive && global_on_key_down) {
        global_on_key_down(k);
    }
}

void UIRoot::on_key_up(input::KeyEvent k) {
    bool exclusive = false;
    auto current = focused_element;
    while (current) {
        if (current->on_key_up) {
            current->on_key_up(k);
            exclusive = current->grabs_keyboard;
            break;
        }

        if (current->id == 0)
            break;
        current = layout_ctx.get_element(current->parent_id);
    }

    if (!exclusive && global_on_key_up) {
        global_on_key_up(k);
    }
}

void UIRoot::on_text(const std::string& t) {
    bool exclusive = false;
    auto current = focused_element;
    while (current) {
        if (current->on_text) {
            current->on_text(t);
            exclusive = current->grabs_keyboard;
            break;
        }

        if (current->id == 0)
            break;
        current = layout_ctx.get_element(current->parent_id);
    }

    if (!exclusive && global_on_text) {
        global_on_text(t);
    }
}

} // namespace agt::ui
