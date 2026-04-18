#include "agt/ui/element.hpp"

namespace agt::ui {

void Element::draw(Cursor cursor, Data& data, std::vector<Element>& element_list) const {
    data.draw_ctx.add_rect_fill({cursor.x, cursor.y, 1}, {width, height}, color);

    cursor.x += padding.left;
    cursor.y += padding.top;

    // need total width and total height to get alignments.
    float free_width = width - padding.left - padding.right;
    float free_height = height - padding.top - padding.bottom;

    // aligning along the direction align all item as one
    if (direction == LayoutDirection::COLUMN) {
        free_width += gap;
        for (auto child_index : children_indices) {
            free_width -= element_list[child_index].width + gap;
        }
        cursor.x += free_width / 2 * static_cast<float>(align_x);
    }
    else {
        free_height += gap;
        for (auto child_index : children_indices) {
            free_height -= element_list[child_index].height + gap;
        }
        cursor.y += free_height / 2 * static_cast<float>(align_y);
    }

    for (auto child_index : children_indices) {
        auto& child = element_list[child_index];

        // aligning against the direction align each element individually
        if (direction == LayoutDirection::COLUMN) {
            child.draw(
                Cursor {
                    cursor.x,
                    cursor.y + (free_height - child.height) / 2 * static_cast<float>(align_y)
                },
                data,
                element_list
            );
            cursor.x += child.width + gap;
        }
        else {
            child.draw(
                Cursor {
                    cursor.x + (free_width - child.width) / 2 * static_cast<float>(align_x),
                    cursor.y
                },
                data,
                element_list
            );
            cursor.y += child.height + gap;
        }      
    }
}

void Element::set_width(float value) {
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

void Element::set_height(float value) {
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
