#include "agt/ui/layout_context.hpp"
#include "agt/ui/element.hpp"
#include "agt/ui/text.hpp"
#include <algorithm>
#include <cassert>
#include <variant>

namespace agt::ui {

void LayoutContext::begin_layout() {
    stack = std::stack<Element>();
    children_stack.clear();
    id_map.clear();
    element_list.clear();
    root_indices.clear();

    stack.push(Element {
        .id = 0,
        .parent_id = 0,
        .position = {
            .z_index = 0,
        },
        .width_config = ElementSize::fixed(width),
        .height_config = ElementSize::fixed(height),
        .width = static_cast<float>(width),
        .height = static_cast<float>(height),
        .background = background,
    });

    id_map.push_back(0);
    max_id = 1;
}

void LayoutContext::end_layout(TextRendering& ctx) {
    // Close the main root element.
    // All remaining childs on children_stack must be root's.
    Element& root = stack.top();
    root.children_slice.offset = element_list.size();

    size_t float_count = 0;

    for (auto iter = children_stack.cbegin(); iter != children_stack.end(); ++iter) {
        const Element child = *iter;

        if (child.position.type != ElementPosition::FLOW) {
            ++float_count;
            stack.push(child);
            continue;
        }

        id_map[child.id] = element_list.size();
        element_list.push_back(child);
        root.children_slice.length += 1;
    }

    for (size_t k = 0; k < float_count; k++) {
        Element child = stack.top();
        stack.pop();

        id_map[child.id] = element_list.size();
        root_indices.push_back(element_list.size());
        element_list.push_back(child);
    }

    id_map[root.id] = element_list.size();
    element_list.push_back(root);
    root_indices.push_back(element_list.size() - 1);

    // resolve parent id for attach element
    for (auto& element : element_list) {
        element.parent_id = id_map[element.parent_id];

        if (element.position.type != ElementPosition::ATTACH_PARENT) {
            continue;
        }

        element.position.attach.id = id_map[element.position.attach.id];
    }

    // z-sorting
    std::sort(
        root_indices.begin(),
        root_indices.end(),
        [this](const size_t a, const size_t b) {
            return element_list[a].position.z_index < element_list[b].position.z_index;
        }
    );

    for (auto root_index : root_indices) {
        // build the visit queue
        queue.push_back(root_index);

        for (size_t qidx = 0; qidx < queue.size(); ++qidx) {
            const Element& element = element_list[queue[qidx]];
            extend_queue(element.children_slice);
        }
       
        fit_width();
        grow_width();
        wrap_text(ctx);
        fit_height();
        grow_height();
        position();

        queue.clear();
    }
}

void LayoutContext::draw(Data& data) {
    for (const auto root_index : root_indices) {
        // Rust's VecDeque when.
        size_t draw_idx = 0;
        queue.push_back(root_index);

        while (draw_idx < queue.size()) {
            const Element& element = element_list[queue[draw_idx]];
            element.draw(data);
            extend_queue(element.children_slice);

            draw_idx++;
        }

        queue.clear();
    }
}

Element* LayoutContext::find_element_at(float x, float y) {
    for (auto iter = root_indices.crbegin(); iter != root_indices.crend(); ++iter) {
        size_t start_idx = queue.size();
        queue.push_back(*iter);
        size_t qidx = start_idx;
        while (qidx < queue.size()) {
            extend_queue(element_list[queue[qidx++]].children_slice);
        }

        for (size_t i = queue.size(); i > start_idx; --i) {
            Element& element = element_list[queue[i - 1]];
            if (x >= element.x && x <= element.x + element.width &&
                y >= element.y && y <= element.y + element.height) {
                queue.clear();
                return &element;
            }
        }
        queue.clear();
    }
    return nullptr;
}

Element* LayoutContext::get_element(size_t index) {
    if (index >= element_list.size()) {
        return nullptr;
    }
    return &element_list[index];
}

void LayoutContext::add_element(const ElementConfig config) {
    open_element(config);
    for (const auto& children : config.children) { add_element(children); }
    close_element();
}

void LayoutContext::open_element(const ElementConfig config) {
    // Text element cannot hold children.
    // TODO reflect that in the configuration, somehow?
    // std::variant<ElementConfig, TextElementConfig, ImageElementConfig, CustomElementConfig>?
    assert(!std::holds_alternative<TextData>(config.data) || config.children.size() == 0);
    // same deal here
    assert(config.position.type == ElementPosition::FLOW || config.position.z_index != 0);

    Element element = Element {
        .id = max_id,
        .parent_id = stack.top().id,
        .position = config.position,
        .width_config = config.width,
        .height_config = config.height,
        .direction = config.direction,
        .align_x = config.align_x,
        .align_y = config.align_y,
        .padding = config.padding,
        .gap = config.gap,        
        .background = config.background,
        .data = config.data,
        .children_slice = {
            .length = config.children.size()
        },
        .grabs_keyboard = config.grabs_keyboard,
        .on_mouse_down = config.on_mouse_down,
        .on_mouse_up = config.on_mouse_up,
        .on_mouse_move = config.on_mouse_move,
        .on_key_down = config.on_key_down,
        .on_key_up = config.on_key_up,
        .on_text = config.on_text
    };

    if (element.position.type == ElementPosition::ATTACH_PARENT) {
        element.position.attach.id = stack.top().id;
    }
    
    max_id++;
    id_map.push_back(0);

    switch (config.width.type) {
        case ElementSize::FIXED: {
            element.width = config.width.fixed_val;
            break;
        }

        case ElementSize::GROW: {
            element.width = config.width.clamp_val.min;
            break;
        }

        case ElementSize::PERCENT: {
            element.width = config.width.percent_val.min;
            break;
        }

        default:
            break;
    }

    switch (config.height.type) {
        case ElementSize::FIXED: {
            element.height = config.height.fixed_val;
            break;
        }

        case ElementSize::GROW: {
            element.height = config.height.clamp_val.min;
            break;
        }

        case ElementSize::PERCENT: {
            element.height = config.height.percent_val.min;
            break;
        }

        default:
            break;
    }

    stack.push(element);
}

void LayoutContext::close_element() {
    Element open_element = stack.top();
    stack.pop();

    size_t float_count = 0;
    open_element.children_slice.offset = element_list.size();

    // Since the extra stack also reverse the children order, we need two passes
    // to A. get them out in insertion order then B. clear from stack.
    // Why not std::queue? Each group of children must be LIFO.
    for (
        auto iter = children_stack.cend() - open_element.children_slice.length; 
        iter != children_stack.cend();
        ++iter
    ) {
        const Element child = *iter;

        if (child.position.type != ElementPosition::FLOW) {
            ++float_count;
            // stack can be borrowed as we do not use for anything right now.
            stack.push(child);
            open_element.children_slice.length -= 1;
            continue;
        }

        id_map[child.id] = element_list.size();
        element_list.push_back(child);
    }

    for (size_t k = 0; k < float_count + open_element.children_slice.length; ++k) {
        children_stack.pop_back();
    }

    // Resolve floating element later to ensure non-floating children are contiguous.
    // Why not reverse the order for this? They undergo z-sorting; std::sort is
    // not stable. Recommend setting proper z level or avoid overlap.
    for (size_t k = 0; k < float_count; k++) {
        Element& child = stack.top();
        id_map[child.id] = element_list.size();
        root_indices.push_back(element_list.size());
        element_list.push_back(child);
        stack.pop();
    }

    // Then put itself to children_stack
    children_stack.push_back(open_element);
}

void LayoutContext::fit_height() {
    for (auto iter = queue.crbegin(); iter != queue.crend(); ++iter) {
        Element& element = element_list[*iter];
        
        if (element.height_config.type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::COLUMN) {
            float height = element.padding.top + element.padding.bottom;
            if (element.children_slice.length > 0) {
                height -= element.gap;

                float total_percent = 0;
                float child_size = 0;

                for (size_t k = 0; k < element.children_slice.length; k++) {
                    const Element& child = element_list[element.children_slice.offset + k];

                    if (child.height_config.type == ElementSize::PERCENT) {
                        total_percent += child.height_config.percent_val.percent;
                    }
                    else {
                        child_size += child.height;
                    }

                    height += element.gap;
                }

                assert(total_percent < 1);
                height += child_size / ( 1-total_percent );
            }
            element.set_height(height);
            continue;
        }
        
        float max_height = 0;

        for (size_t k = 0; k < element.children_slice.length; k++) {
            const Element& child = element_list[element.children_slice.offset + k];
            max_height = std::max(max_height, child.height);
        }

        max_height += element.padding.top + element.padding.bottom;
        element.set_height(max_height);
    }
}

void LayoutContext::fit_width() {
    for (auto iter = queue.crbegin(); iter != queue.crend(); ++iter) {
        Element& element = element_list[*iter];

        if (element.width_config.type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::ROW) {
            float width = element.padding.left + element.padding.right;
            if (element.children_slice.length > 0) {
                width -= element.gap;

                float total_percent = 0;
                float child_size = 0;

                for (size_t k = 0; k < element.children_slice.length; k++) {
                    const Element& child = element_list[element.children_slice.offset + k];

                    if (child.width_config.type == ElementSize::PERCENT) {
                        total_percent += child.width_config.percent_val.percent;
                    }
                    else {
                        child_size += child.width;
                    }

                    width += element.gap;
                }

                assert(total_percent < 1);
                width += child_size / ( 1-total_percent );
            }
            element.set_width(width);
            continue;
        }
        
        float max_width = 0;

        for (size_t k = 0; k < element.children_slice.length; k++) {
            const Element& child = element_list[element.children_slice.offset + k];
            max_width = std::max(max_width, child.width);
        }

        max_width += element.padding.left + element.padding.right;
        element.set_width(max_width);
    }
}

void LayoutContext::grow_height() {
    // Size the children from their parent
    for (auto iter = queue.cbegin(); iter != queue.cend(); ++iter) {
        Element& element = element_list[*iter];

        if (element.children_slice.length == 0) {
            continue;
        }

        float content_height = element.height - element.padding.top - element.padding.bottom;
        const float child_height = content_height
                                   - (element.children_slice.length - 1) * element.gap;

        // Percent sizing go here, as if the parent is grow, it must have been grown
        // by their grandparent.
        for (size_t k = 0; k < element.children_slice.length; ++k) {
            Element& child = element_list[element.children_slice.offset + k];

            if (child.height_config.type != ElementSize::PERCENT) {
                continue;
            }

            child.set_height(child_height);
        }

        if (element.direction == LayoutDirection::ROW) {
            // Row layout so just make grow span the element
            for (size_t k = 0; k < element.children_slice.length; ++k) {
                Element& child = element_list[element.children_slice.offset + k];

                if (child.height_config.type != ElementSize::GROW) {
                    continue;
                }

                child.set_height(content_height);
            }

            continue;
        }

        // Column layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        content_height += element.gap;

        std::vector<size_t> grow_child_ref;
        grow_child_ref.reserve(element.children_slice.length);

        for (size_t k = 0; k < element.children_slice.length; ++k) {
            const Element& child = element_list[element.children_slice.offset + k];
            content_height -= child.height + element.gap;

            if (child.height_config.type == ElementSize::GROW) {
                grow_child_ref.push_back(element.children_slice.offset + k);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (content_height <= 0 || grow_child_ref.size() == 0) {
            continue;
        }

        std::sort(
            grow_child_ref.begin(),
            grow_child_ref.end(),
            [this](const size_t a, const size_t b) {
                return element_list[a].height < element_list[b].height;           
            }
        );

        // Share the grow value based on size
        size_t cr_index = 1;
        float grow_amount = 0;

        while (content_height > 0 && grow_child_ref.size() > 0) {
            if (cr_index >= grow_child_ref.size() || grow_child_ref.size() == 1) {
                grow_amount = content_height / grow_child_ref.size();
            }
            else {
                const size_t a = grow_child_ref[cr_index], b = grow_child_ref[cr_index - 1];

                if (element_list[a].height <= element_list[b].height) {
                    cr_index += 1;
                    continue;
                }

                grow_amount = std::min(
                    element_list[a].height - element_list[b].height,
                    content_height / (uint32_t) cr_index
                );
            }
           
            // Has to remove element mid-iteration so cannot use range/iterator
            for (auto ref_index = 0; ref_index < cr_index; ++ref_index) {
                const size_t child_index = grow_child_ref[ref_index];

                float expected_height = element_list[child_index].height + grow_amount;

                element_list[child_index].set_height(
                    element_list[child_index].height + grow_amount    
                );
                content_height -= grow_amount;

                if (expected_height > element_list[child_index].height) {                    
                    content_height += expected_height - element_list[child_index].height;

                    grow_child_ref.erase(grow_child_ref.begin() + ref_index);
                    ref_index -= 1;
                    cr_index -= 1;
                }
            }
        }
    }
}

void LayoutContext::grow_width() {
    // Size the children, from their parent
    for (auto iter = queue.cbegin(); iter != queue.cend(); ++iter) {
        Element& element = element_list[*iter];

        if (element.children_slice.length == 0) {
            continue;
        }

        float content_width = element.width - element.padding.left - element.padding.right;
        const float child_width = content_width
                                  - (element.children_slice.length - 1) * element.gap;

        // Percent sizing go here, as if the parent is grow, it must have been grown
        // by their grandparent.
        for (size_t k = 0; k < element.children_slice.length; ++k) {
            Element& child = element_list[element.children_slice.offset + k];
            
            if (child.width_config.type != ElementSize::PERCENT) {
                continue;
            }

            child.set_width(child_width);
        }

        if (element.direction == LayoutDirection::COLUMN) {
            // Column layout so just make grow span the element
            for (size_t k = 0; k < element.children_slice.length; ++k) {
                Element& child = element_list[element.children_slice.offset + k];

                if (child.width_config.type != ElementSize::GROW) {
                    continue;
                }

                child.set_width(content_width);
            }

            continue;
        }

        // Row layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        content_width += element.gap;

        std::vector<size_t> grow_child_ref;
        grow_child_ref.reserve(element.children_slice.length);

        for (size_t k = 0; k < element.children_slice.length; ++k) {
            const Element& child = element_list[element.children_slice.offset + k];
            content_width -= child.width + element.gap;

            if (child.width_config.type == ElementSize::GROW) {
                grow_child_ref.push_back(element.children_slice.offset + k);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (content_width <= 0 || grow_child_ref.size() == 0) {
            continue;
        }

        std::sort(
            grow_child_ref.begin(),
            grow_child_ref.end(),
            [this](const size_t a, const size_t b) {
                return element_list[a].width < element_list[b].width;              
            }
        );

        // Share the grow value based on width
        size_t cr_index = 1;
        float grow_amount = 0;

        while (content_width > 0 && grow_child_ref.size() > 0) {
            if (cr_index >= grow_child_ref.size() || grow_child_ref.size() == 1) {
                grow_amount = content_width / grow_child_ref.size();
            }
            else {
                const size_t a = grow_child_ref[cr_index], b = grow_child_ref[cr_index - 1];

                if (element_list[a].width <= element_list[b].width) {
                    cr_index += 1;
                    continue;
                }

                grow_amount = std::min(
                    element_list[a].width - element_list[b].width,
                    content_width / (uint32_t) cr_index
                );
            }

            // Has to remove element mid-iteration so cannot use range/iterator
            for (auto ref_index = 0; ref_index < cr_index; ++ref_index) {
                size_t child_index = grow_child_ref[ref_index];

                float expected_width = element_list[child_index].width + grow_amount;

                element_list[child_index].set_width(
                    element_list[child_index].width + grow_amount
                );
                content_width -= grow_amount;

                if (expected_width > element_list[child_index].width) {
                    content_width += expected_width - element_list[child_index].width;

                    grow_child_ref.erase(grow_child_ref.begin() + ref_index);
                    ref_index -= 1;
                    cr_index -= 1;
                }
            }
        }
    }
}

void LayoutContext::wrap_text(TextRendering& ctx) {
    // TODO maybe move by word and also cache word size?
    // since text element cannot hold children any direction will work
    for (size_t qidx : queue) {
        auto& element = element_list[qidx];
        TextData* data = std::get_if<TextData>(&element.data);
        if (data == nullptr) {
            continue;
        }

        data->line_info.clear();

        const uint32_t space_width = ctx.get_char(32).advance >> 6;

        const float max_width = element.width - element.padding.left - element.padding.right;
        uint32_t line_width = 0;
        uint32_t word_width = 0;
        size_t line_end = 0;
        size_t word_end = 0;

        size_t idx = 0;
        const size_t length = data->content.size();

        while (idx != length) {
            const uint32_t codepoint = get_codepoint(data->content, idx);

            if (codepoint == 32) {
                word_end = idx - 1;

                if (line_width <= 0 && word_width > max_width) {
                    data->line_info.push_back({
                        .limit = word_end,
                        .width = word_width                              
                    });

                    word_width = 0;
                    idx++;
                    continue;
                }

                if (line_width + word_width + space_width > max_width) {
                    data->line_info.push_back({
                        .limit = line_end,
                        .width = line_width,                              
                    });

                    line_end = word_end;
                    line_width = word_width;
                    word_width = 0;
                    idx++;
                    continue;
                }

                line_width += word_width + (line_width == 0 ? 0 : space_width);
                line_end = word_end;
                word_width = 0;
                idx++;
                continue;
            }

            word_width += ctx.get_char(codepoint).advance >> 6;
            idx++;
            continue;
        }

        // add the remaining line to the context
        if (line_width > 0) {
            if (line_width + word_width + space_width > max_width) {
                data->line_info.push_back({
                    .limit = line_end,
                    .width = line_width,                               
                });
                data->line_info.push_back({
                    .limit = idx,
                    .width = word_width
                });
            }
            else { 
                data->line_info.push_back({
                    .limit = idx,
                    .width = line_width + word_width + space_width
                });
            }
        }
        else if (word_width > 0) {
            data->line_info.push_back({
                .limit = idx,
                .width = word_width        
            });
        }
        else if (data->content.empty()) {
            data->line_info.push_back({
                .limit = 0,
                .width = 0
            });
        }

        // set the height
        element.set_height(ctx.line_height * data->line_info.size() + element.padding.top + element.padding.bottom);
    }
}

void LayoutContext::position() {
    // Since draw call is not recursive anymore, this become an explicit step
    // should be simple however.

    // Resolve the root first
    Element& root_element = element_list[queue.front()];
    if (root_element.id != 0) {
        switch (root_element.position.type) {
        case ElementPosition::ATTACH_PARENT: {
            Element& parent = element_list[root_element.position.attach.id];
            root_element.x = parent.x;
            root_element.y = parent.y;

            // first locate the attach point on parent
            auto parent_val = static_cast<int>(root_element.position.attach.parent);
            // modulo yield left/center/right component
            root_element.x += parent.width / 2 * (parent_val % 3);
            // division yield top/center/bottom component
            root_element.y += parent.height / 2 * (int)(parent_val / 3);

            // repeat!
            auto child_val = static_cast<int>(root_element.position.attach.child);
            root_element.x -= root_element.width / 2 * (child_val % 3);
            root_element.y -= root_element.height / 2 * (int)(child_val / 3);
            break;
        }

        case ElementPosition::ABSOLUTE: {
            root_element.x = root_element.position.position.x;
            root_element.y = root_element.position.position.y;
            break;
        }

        default:
            break;
        }
    }    
    
    for (auto iter = queue.cbegin(); iter != queue.cend(); ++iter) {
        const Element& element = element_list[*iter];

        // Parent position their children.
        if (element.children_slice.length == 0) {
            continue;
        }

        Cursor cursor = {
            .x = element.x + element.padding.left,
            .y = element.y + element.padding.top,
        };

        float free_width = element.width - element.padding.left - element.padding.right;
        float free_height = element.height - element.padding.top - element.padding.bottom;

        if (element.direction == LayoutDirection::COLUMN) {
            free_height += element.gap;
            for (size_t k = 0; k < element.children_slice.length; ++k) {
                free_height -= element_list[element.children_slice.offset + k].height
                               + element.gap;
            }
            cursor.y += free_height / 2 * static_cast<float>(element.align_y);
        }
        else {
            free_width += element.gap;
            for (size_t k = 0; k < element.children_slice.length; ++k) {
                free_width -= element_list[element.children_slice.offset + k].width
                              + element.gap;
            }
            cursor.x += free_width / 2 * static_cast<float>(element.align_x);
        }

        for (size_t k = 0; k < element.children_slice.length; ++k) {
            Element& child = element_list[element.children_slice.offset + k];

            if (element.direction == LayoutDirection::COLUMN) {
                child.x = cursor.x + (free_width - child.width) / 2
                          * static_cast<float>(element.align_x);
                child.y = cursor.y;

                cursor.y += child.height + element.gap;
            }
            else {
                child.x = cursor.x;
                child.y = cursor.y + (free_height - child.height) / 2
                          * static_cast<float>(element.align_y);

                cursor.x += child.width + element.gap;
            }
        }
    }
}

void LayoutContext::extend_queue(const ElementSlice& slice) {
    for (size_t count = 0; count < slice.length; ++count) {
        queue.push_back(slice.offset + count);
    }
}

} // namespace agt::ui
