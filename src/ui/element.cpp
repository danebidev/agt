#include "agt/ui/element.hpp"

namespace agt::ui {

void Element::draw(Cursor cursor, Data& data, std::vector<Element>& element_list) {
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

} // namespace agt::ui
