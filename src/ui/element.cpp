#include "agt/ui/element.hpp"
#include "agt/ui/text.hpp"
#include "agt/ui/utils.hpp"

template<class... Ts>
struct overloads : Ts... { using Ts::operator()...; };

namespace agt::ui {

void Element::draw(Data& data) const {   
    data.draw_ctx.add_rect_fill({x, y, 0}, {width, height}, background);

    std::visit(overloads {
        [&, this] (std::monostate){ }, // do nothing
        [&, this] (TextData pl)   { draw_text(data, pl); },
        [&, this] (CustomData cb) { cb(data, this); }
    }, this->data);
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

void Element::draw_text(Data& data, const TextData payload) const {
    size_t idx = 0;

    Cursor cursor = {
        .x = x + padding.left,
        .y = y + padding.top,
    };

    // it is guaranteed that text element does not have siblings.
    const float line_width = width - padding.left - padding.right;

    for (const auto& line : payload.line_info) {
        Cursor line_cursor = cursor;

        line_cursor.x += (line_width - line.width) / 2. * static_cast<uint32_t>(payload.config.alignment);
        line_cursor.y += data.text_render.ascent;

        while (idx <= line.limit) {
            const uint32_t codepoint = get_codepoint(payload.content, idx);
            const auto character = data.text_render.get_char(codepoint);
            const int32_t index = data.text_render.get_glyph_texture(data.draw_ctx, codepoint);

            data.draw_ctx.add_rect_fill(
                {line_cursor.x + character.bearing.x, line_cursor.y - character.bearing.y, 1},
                character.sz,
                {0, 0, 0},
                index
            );
            line_cursor.x += character.advance >> 6;
            ++idx;
        }

        // idx is currently at a break-character.
        ++idx;
        cursor.y += data.text_render.line_height;
    }   
}

} // namespace agt::ui
