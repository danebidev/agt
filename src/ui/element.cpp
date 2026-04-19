#include "agt/ui/element.hpp"
#include "agt/ui/text.hpp"
#include "agt/ui/utils.hpp"

template<class... Ts>
struct overloads : Ts... { using Ts::operator()...; };

namespace agt::ui {

void Element::draw(Cursor cursor, Data& data, const std::vector<Element>& element_list) const {
    // idk if I am doing this right
    data.draw_ctx.add_rect_fill({cursor.x, cursor.y, 1}, {width, height}, background);

    std::visit(overloads {
        [&, this] (std::monostate){ }, // do nothing
        [&, this] (TextData pl)   { draw_text(cursor, data, pl); },
        [&, this] (CustomData cb) { cb(cursor, data, this); }
    }, this->data);

    cursor.x += padding.left;
    cursor.y += padding.top;

    // need total width and total height to get alignments.
    float free_width = width - padding.left - padding.right;
    float free_height = height - padding.top - padding.bottom;

    // aligning along the direction align all item as one
    if (direction == LayoutDirection::COLUMN) {
        free_width += gap;
        for (const auto child_index : children_indices) {
            free_width -= element_list[child_index].width + gap;
        }
        cursor.x += free_width / 2 * static_cast<float>(align_x);
    }
    else {
        free_height += gap;
        for (const auto child_index : children_indices) {
            free_height -= element_list[child_index].height + gap;
        }
        cursor.y += free_height / 2 * static_cast<float>(align_y);
    }

    for (const auto child_index : children_indices) {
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

void Element::set_width(const float value) {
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

void Element::set_height(const float value) {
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

void Element::draw_text(Cursor cursor, Data& data, const TextData payload) const {
    cursor.x += padding.left;
    cursor.y += padding.top;

    size_t idx = 0;
    float line_start = cursor.x;

    for (auto& line : payload.line_info) {
        cursor.y += data.text_render.ascent;
    
        while (idx <= line.limit) {
            uint32_t codepoint = get_codepoint(payload.content, idx);
            auto character = data.text_render.get_char(codepoint);
            int32_t index = data.text_render.get_glyph_texture(data.draw_ctx, codepoint);
            data.draw_ctx.add_rect_fill(
                {cursor.x + character.bearing.x, cursor.y - character.bearing.y, 1},
                character.sz,
                {1., 1., 1.},
                index
            );
            cursor.x += character.advance >> 6;
            ++idx;
        }

        // idx is currently at a break-character.
        ++idx;
        // advance cursor one line down; already moved by ascent.
        cursor.x = line_start;
        cursor.y += data.text_render.line_height - data.text_render.ascent;
    }   
}

} // namespace agt::ui
