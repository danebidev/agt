#include <agt/ui/widgets/hbox.hpp>

#include <agt/ui/node.hpp>

namespace agt::ui {

size HBox::measure(constraints c, Data& data) {
    uint32_t total_w = 0;
    uint32_t max_h   = 0;

    bool first = true;
    for (auto& child : children) {
        size cs = child.measure(c, data);

        if (!first)
            total_w += spacing;
        first = false;

        total_w += cs.width;
        max_h = std::max(max_h, cs.height);
    }

    total_w = std::clamp(total_w, c.min_w, c.max_w);
    max_h = std::clamp(max_h,   c.min_h, c.max_h);

    return { total_w, max_h };
}

void HBox::layout(rect r, Data& data) {
    uint32_t cursor_x = r.x;

    for (auto& child : children) {
        size cs = child.measure(
            constraints{
                .min_w = 0,
                .max_w = r.w,
                .min_h = 0,
                .max_h = r.h
            }, data
        );

        rect child_rect{
            cursor_x,
            r.y,
            r.z + 1,
            cs
        };

        child.layout(child_rect, data);
        cursor_x += cs.width + spacing;
    }
}

void HBox::draw(rect, Data& data) {
    for (auto& child : children) {
        child.draw(data);
    }
}

Node* HBox::find_node_at(glm::uvec2 p, rect r, Data& d) {
    if (!r.contains(p))
        return nullptr;

    for (auto& child : children) {
        if (auto found = child.find_node_at(p, d)) {
            return found;
        }
    }

    return nullptr;
}

bool HBox::on_mouse_move(glm::uvec2 p, rect, Data& d) {
    bool handled = false;
    for (auto& child : children) {
        if (child.on_mouse_move(p, d)) {
            handled = true;
        }
    }
    return handled;
}

} // namespace agt::ui
