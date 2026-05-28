#include <agt/ui/element.hpp>
#include <agt/ui/ui.hpp>

#include <dwhbll/console/Logging.h>

namespace agt::ui {

void UIRoot::update(uint32_t dt) {
    callback(dt);
}

bool UIRoot::compute_layout() {
    layout_ctx.begin_layout();
    generator(layout_ctx);
    dirty = layout_ctx.end_layout(data.fonts);
    return dirty;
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
    dirty = true;
}

void UIRoot::on_mouse_down(input::MouseButton b) {
    dirty = true;
    auto current = layout_ctx.find_element_at(last_mouse_pos.x, last_mouse_pos.y);
    focused_element_id = current ? current->id : 0;
    pressed_element_id = focused_element_id;

    bubble_event(focused_element_id, [&](Element& e) {
        if (e.on_mouse_down) {
            e.on_mouse_down(b);
            return true;
        }
        return false;
    });
}

void UIRoot::on_mouse_up(input::MouseButton b) {
    dirty = true;
    auto current = layout_ctx.find_element_at(last_mouse_pos.x, last_mouse_pos.y);
    
    if (pressed_element_id != 0 && current && current->id == pressed_element_id) {
        bubble_event(pressed_element_id, [&](Element& e) {
            if (e.on_click) {
                e.on_click(b);
                return true;
            }
            return false;
        });
    }

    bubble_event(pressed_element_id, [&](Element& e) {
        if (e.on_mouse_up) {
            e.on_mouse_up(b);
            return true;
        }
        return false;
    });

    pressed_element_id = 0;
}

void UIRoot::on_mouse_move(input::MouseMotion m) {
    dirty = true;
    last_mouse_pos = m.pos;
    auto current = layout_ctx.find_element_at(last_mouse_pos.x, last_mouse_pos.y);
    size_t current_id = current ? current->id : 0;

    if (current_id != hovered_element_id) {
        if (hovered_element_id != 0) {
            bubble_event(hovered_element_id, [](Element& e) {
                if (e.on_hover) { e.on_hover(false); return true; }
                return false;
            });
        }
        hovered_element_id = current_id;
        if (hovered_element_id != 0) {
            bubble_event(hovered_element_id, [](Element& e) {
                if (e.on_hover) { e.on_hover(true); return true; }
                return false;
            });
        }
    }

    bubble_event(hovered_element_id, [&](Element& e) {
        if (e.on_mouse_move) {
            e.on_mouse_move(m);
            return true;
        }
        return false;
    });
}

void UIRoot::on_key_down(input::KeyEvent k) {
    dirty = true;
    bool exclusive = false;
    bubble_event(focused_element_id, [&](Element& e) {
        if (e.on_key_down) {
            e.on_key_down(k);
            exclusive = e.grabs_keyboard;
            return true;
        }
        return false;
    });

    if (!exclusive && global_on_key_down) {
        global_on_key_down(k);
    }
}

void UIRoot::on_key_up(input::KeyEvent k) {
    dirty = true;
    bool exclusive = false;
    bubble_event(focused_element_id, [&](Element& e) {
        if (e.on_key_up) {
            e.on_key_up(k);
            exclusive = e.grabs_keyboard;
            return true;
        }
        return false;
    });

    if (!exclusive && global_on_key_up) {
        global_on_key_up(k);
    }
}

void UIRoot::on_text(const std::string& t) {
    dirty = true;
    bool exclusive = false;
    bubble_event(focused_element_id, [&](Element& e) {
        if (e.on_text) {
            e.on_text(t);
            exclusive = e.grabs_keyboard;
            return true;
        }
        return false;
    });

    if (!exclusive && global_on_text) {
        global_on_text(t);
    }
}

void UIRoot::bubble_event(size_t id, std::function<bool(Element&)> callback) {
    if (id == 0)
        return;

    Element* current = layout_ctx.get_element_by_id(id);

    while (current) {
        if (callback(*current)) {
            break;
        }

        if (current->id == 0)
            break;
        current = layout_ctx.get_element(current->parent_id);
    }
}

} // namespace agt::ui
