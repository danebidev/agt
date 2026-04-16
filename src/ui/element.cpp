#include "agt/ui/element.hpp"

namespace agt::ui {

void Element::draw(Cursor cursor, Data& data, std::vector<Element>& element_list) const {
    data.draw_ctx.add_rect_fill({cursor.x, cursor.y, 1}, {width, height}, color);

    cursor.x += padding.left;
    cursor.y += padding.top;

    for (auto& child_index : children_indices) {
        auto& child = element_list[child_index];
        child.draw(cursor, data, element_list);
        if (direction == LayoutDirection::COLUMN) {
            cursor.x += child.width + gap;
        }
        else {
            cursor.y += child.height + gap;
        }
    }
}

void Element::set_width(uint32_t value) {
    switch (width_config.type) {
        case ElementSize::FIT:
        case ElementSize::GROW:
            width = width_config.clamp_val.clamp(value);
            break;

        case ElementSize::PERCENT:
            width = width_config.percent_val.apply(value);
            break;

        default:
            break;
    }
}

void Element::set_height(uint32_t value) {
    switch (height_config.type) {
        case ElementSize::FIT:
        case ElementSize::GROW:
            height = height_config.clamp_val.clamp(value);
            break;

        case ElementSize::PERCENT:
            height = height_config.percent_val.apply(value);
            break;

        default:
            break;
    }
}

} // namespace agt::ui
