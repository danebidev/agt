#include <agt/ui/widgets/button.hpp>

#include <agt/ui/ui.hpp>
#include <agt/ui/node.hpp>

#include <dwhbll/console/Logging.h>

#include <variant>

namespace agt::ui {

Button::Button(std::string s, uint32_t padding_)
    : padding(padding_) {
    label_node = std::make_unique<Node>(Label{s});
}

size Button::measure(constraints c, Data& d) {
    if(!label_node) return { 0, 0 };

    size s = label_node->measure(c, d);
    return { s.width + 2 * padding, s.height + 2 * padding };
}

void Button::layout(rect r, Data& d) {
    if(!label_node) return;

    size s = label_node->measure({}, d);

    uint32_t lx = r.x + (r.w > s.width ? (r.w - s.width) / 2 : 0);
    uint32_t ly = r.y + (r.h > s.height ? (r.h - s.height) / 2 : 0);

    label_node->layout({lx, ly, r.z + 1, s}, d);
}

void Button::draw(rect r, Data& data) {
    glm::vec3 color = { 0.1f, 0.1f, 0.1f };
    if (pressed) color = { 0.0f, 0.0f, 0.6f };
    else if (hovered) color = { 0.3f, 0.3f, 0.3f };

    data.draw_ctx.add_rect_fill({ r.x, r.y, r.z }, { r.w, r.h }, color);
    if(label_node) {
        label_node->draw(data);
    }
    data.draw_ctx.add_rect({ r.x, r.y, r.z }, { r.w, r.h }, { 0.5f, 0.5f, 0.5f });
}

bool Button::on_mouse_down(input::MouseButton, rect, Data&) {
    pressed = true;
    return true;
}

bool Button::on_mouse_up(input::MouseButton, rect, Data&) {
    pressed = false;
    return true;
}

bool Button::on_mouse_move(glm::vec2 p, rect r, Data&) {
    hovered = r.contains(p);
    return true;
}

void Button::set_text(std::string s) {
    if (label_node) {
        if (auto* label = std::get_if<Label>(&label_node->widget)) {
            label->text = s;
        }
    }
}

}
