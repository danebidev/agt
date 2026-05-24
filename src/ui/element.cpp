#include "agt/ui/element.hpp"
#include "agt/ui/text.hpp"
#include "agt/ui/utils.hpp"

template<class... Ts>
struct overloads : Ts... { using Ts::operator()...; };

namespace agt::ui {

void Element::draw(Data& data) const {   
    if (background)
        data.draw_ctx.add_rect_fill({x, y, 0.0f}, {width, height}, *background);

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
    if (payload.content.empty())
        return;

    size_t idx = 0;

    const float line_width = width - padding.left - padding.right;
    const float content_height = height - padding.top - padding.bottom;

    const auto& metrics = data.fonts.get_metrics(payload.config.font_id, payload.config.font_size);

    const float text_height = metrics.line_height * (payload.line_info.size() - 1)
                                     + (metrics.ascent - metrics.descent);

    // vertically center the block of text
    float vertical_offset = (content_height - text_height) / 2.0f;
    if (vertical_offset < 0) vertical_offset = 0;

    Cursor cursor = {
        .x = x + padding.left,
        .y = y + padding.top + vertical_offset,
    };

    // positive is towards the camera, so this puts the text slightly in front
    const float text_z = static_cast<float>(position.z_index) + 0.1f;

    for (const auto& line : payload.line_info) {
        Cursor line_cursor = cursor;

        line_cursor.x += (line_width - line.width) / 2.0f * static_cast<uint32_t>(payload.config.alignment);
        line_cursor.y += metrics.ascent;

        // baseline must be at an integer position or we get blurry text
        float rounded_y = std::round(line_cursor.y);

        while (idx <= line.limit) {
            const uint32_t codepoint = get_codepoint(payload.content, idx);
            const auto character = data.fonts.get_glyph(payload.config.font_id, payload.config.font_size,
                    codepoint);
            const int32_t index = data.fonts.get_glyph_texture(data.draw_ctx, payload.config.font_id,
                                                               payload.config.font_size, codepoint);

            data.draw_ctx.add_rect_fill(
                { std::round(line_cursor.x + character.bearing.x),
                  std::round(rounded_y - character.bearing.y), text_z },
                character.sz,
                {1, 1, 1},
                index
            );
            line_cursor.x += character.advance >> 6;
            ++idx;
        }

        // idx is currently at a break-character.
        ++idx;
        cursor.y += metrics.line_height;
    }   
}

} // namespace agt::ui
