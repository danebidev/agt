#include "agt/ui/layout_context.hpp"
#include "agt/ui/element.hpp"
#include <algorithm>

namespace agt::ui {

void LayoutContext::begin_layout() {
    element_stack.clear();
    post_order_element.clear();
    max_id = 1;

    // Add implicit root element
    element_stack.push_back(Element{
        .width = width,
        .height = height,
        .id = 0,
        // Just to be safe with the layout algo.
        .size_config = {
            .width = ElementSize::fixed(width),
            .height = ElementSize::fixed(height)
        },
        .color = background,
    });
}

void LayoutContext::end_layout() {
    // Put the root element on the stack
    post_order_element.push_back(element_stack.back());

    fit_element_width(post_order_element);
    grow_element_width(post_order_element);
    fit_element_height(post_order_element);
    grow_element_height(post_order_element);
}

void LayoutContext::draw(Data& data) {
    post_order_element.back().draw({0, 0}, data, post_order_element);
}

void LayoutContext::add_element(ElementConfig config) {
    open_element(config);
    for (auto& children : config.children) { add_element(children); }
    close_element();
}

void LayoutContext::open_element(ElementConfig config) {
    element_stack.push_back(
        Element{
            .id = max_id,
            .size_config = {.width = config.width, .height = config.height},
            .direction = config.direction,
            .padding = config.padding,
            .gap = config.gap,
            .color = config.color
        }
    );
    max_id += 1;
}

void LayoutContext::close_element() {
    // Stack top = the element opened;
    // Stack next-top = parent of the opened element;

    Element current = std::move(element_stack.back());
    element_stack.pop_back();
    Element parent = std::move(element_stack.back());
    element_stack.pop_back();

    switch (current.size_config.width.size_type) {
        case ElementSize::FIXED: {
            current.width = current.size_config.width.int_val;
            break;
        }

        case ElementSize::GROW: {
            current.width = current.size_config.width.clamp_val.min;
            break;
        }

        default:
            break;
    }

    switch (current.size_config.height.size_type) {
        case ElementSize::FIXED: {
            current.height = current.size_config.height.int_val;
        }

        case ElementSize::GROW: {
            current.height = current.size_config.height.clamp_val.min;
            break;
        }

        default:
            break;
    }

    post_order_element.push_back(current);
    parent.children_indices.push_back(post_order_element.size() - 1);
    element_stack.push_back(parent);
}

// -------

static uint32_t clamp_value(uint32_t value, Clamp clamp) {
    // ignore invalid max value
    if (clamp.max <= clamp.min) {
        return std::max(value, clamp.min);
    }
     
    return std::min(std::max(value, clamp.min), clamp.max);
}

static void fit_element_width(std::vector<Element>& elements_list) {
    for (auto& element : elements_list) {
        if (element.size_config.width.size_type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::COLUMN) {
            // the loop add one extra gap, so a subtraction is needed here
            element.width = element.padding.left + element.padding.right - element.gap;

            for (auto child_index : element.children_indices) {
                element.width += elements_list[child_index].width + element.gap;
            }

            // clamp the width to min-max
            element.width = clamp_value(element.width, element.size_config.width.clamp_val);

            continue;
        }

        element.width = 0;

        for (auto child_index : element.children_indices) {
            element.width = std::max(element.width, elements_list[child_index].width);
        }

        element.width += element.padding.left + element.padding.right;

        element.width = clamp_value(element.width, element.size_config.width.clamp_val);
    }
}

static void fit_element_height(std::vector<Element>& elements_list) {
    for (auto& element : elements_list) {
        if (element.size_config.height.size_type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::ROW) {
            // the loop add one extra gap so we subtract to counteract
            element.height = element.padding.top + element.padding.bottom - element.gap;

            for (auto child_index : element.children_indices) {
                element.height += elements_list[child_index].height + element.gap;
            }

            continue;
        }
        
        element.height = 0;

        for (auto child_index : element.children_indices) {
            element.height = std::max(element.height, elements_list[child_index].height);
        }

        element.height += element.padding.top + element.padding.bottom;
    }
}

static void grow_element_height(std::vector<Element> &elements_list) {
    // Size the children from their parent
    auto end = elements_list.rend();
    for (auto it = elements_list.rbegin(); it != end; ++it) {
        auto& element = *it;

        if (element.children_indices.size() == 0) {
            continue;
        }

        uint32_t extra_height = element.height - element.padding.top - element.padding.bottom;

        if (element.direction == LayoutDirection::COLUMN) {
            // Column layout so just make grow span the element
            for (auto child_index : element.children_indices) {
                if (elements_list[child_index].size_config.height.size_type != ElementSize::GROW) {
                    continue;
                }

                elements_list[child_index].height = extra_height; 
            }

            continue;
        }

        // Row layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        extra_height += element.gap;
        std::vector<size_t> grow_child_indices;
        grow_child_indices.reserve(element.children_indices.size());
        
        for (auto child_index : element.children_indices) {
            extra_height -= elements_list[child_index].height + element.gap;

            if (elements_list[child_index].size_config.height.size_type == ElementSize::GROW) {
                grow_child_indices.push_back(child_index);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (extra_height <= 0 || grow_child_indices.size() == 0) {
            continue;
        }

        std::sort(
            grow_child_indices.begin(), grow_child_indices.end(),
            [&elements_list](size_t a, size_t b) {
                return elements_list[a].height < elements_list[b].height;
            }
        );

        // Distribute the grow size equally to all elements
        // Prioritize smaller one until everyone is equal in size.
        for (size_t index = 1; index < grow_child_indices.size(); ++index) {
            size_t i = grow_child_indices[index], j = grow_child_indices[index-1];
            uint32_t grow_amount = elements_list[i].height - elements_list[j].height;

            if (grow_amount > 0) {
                // Make sure we dont overgrow.
                if (grow_amount * index < extra_height) {
                    grow_amount = extra_height / index;
                    extra_height = 0; 
                }

                for (size_t gci = 0; gci < index; gci++) {
                    size_t child_index = grow_child_indices[gci];

                    elements_list[child_index].height += grow_amount;
                    Clamp clamp = elements_list[child_index].size_config.height.clamp_val;

                    // cant use clamp_value helper here as we also want to remove
                    // the maximum grown element
                    if (clamp.max > clamp.min && elements_list[child_index].height > clamp.max) {
                        extra_height += elements_list[child_index].height - clamp.max;
                        elements_list[child_index].height = clamp.max;

                        grow_child_indices.erase(grow_child_indices.begin() + gci);
                        gci -= 1;
                        index -= 1;
                    }
                }

                if (extra_height == 0) {
                    break;
                }
            }
        }

        while (extra_height > 0) {
            uint32_t grow_amount = extra_height / grow_child_indices.size();

            // Something about integer-size is that you can have this scenario...
            if (grow_amount == 0) {
                break;
            }

            for (size_t gci = 0; gci < grow_child_indices.size(); gci++) {
                size_t child_index = grow_child_indices[gci];
    
                elements_list[child_index].height += grow_amount;
                extra_height -= grow_amount;

                Clamp clamp = elements_list[child_index].size_config.height.clamp_val;

                if (clamp.max > clamp.min && elements_list[child_index].height > clamp.max) {
                    extra_height += elements_list[child_index].height - clamp.max;
                    elements_list[child_index].height = clamp.max;

                    grow_child_indices.erase(grow_child_indices.begin() + gci);
                    gci -= 1;
                }
            }
        }
    }
}

static void grow_element_width(std::vector<Element> &elements_list) {
    // Size the children, from their parent
    auto end = elements_list.rend();
    for (auto it = elements_list.rbegin(); it != end; ++it) {
        auto& element = *it;

        if (element.children_indices.size() == 0) {
            continue;
        }

        uint32_t extra_width = element.width - element.padding.left - element.padding.right;

        if (element.direction == LayoutDirection::ROW) {
            // Row layout so just make grow span the element
            for (auto child_index : element.children_indices) {
                if (elements_list[child_index].size_config.width.size_type != ElementSize::GROW) {
                    continue;
                }

                elements_list[child_index].width = extra_width; 
            }

            continue;
        }

        // Column layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        extra_width += element.gap;
        std::vector<size_t> grow_child_indices;
        grow_child_indices.reserve(element.children_indices.size());
        
        for (auto child_index : element.children_indices) {
            extra_width -= elements_list[child_index].width + element.gap;

            if (elements_list[child_index].size_config.width.size_type == ElementSize::GROW) {
                grow_child_indices.push_back(child_index);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (extra_width <= 0 || grow_child_indices.size() == 0) {
            continue;
        }

        std::sort(
            grow_child_indices.begin(), grow_child_indices.end(),
            [&elements_list](size_t a, size_t b) {
                return elements_list[a].width < elements_list[b].width;
            }
        );

        // Distribute the grow size equally to all elements
        // Prioritize smaller one until everyone is equal in size.
        for (size_t index = 1; index < grow_child_indices.size(); ++index) {
            size_t i = grow_child_indices[index], j = grow_child_indices[index-1];
            uint32_t grow_amount = elements_list[i].width - elements_list[j].width;

            if (grow_amount > 0) {
                // Make sure we dont overgrow.
                if (grow_amount * index < extra_width) {
                    grow_amount = extra_width / index;
                    extra_width = 0; 
                }

                for (size_t id = 0; id < index; id++) {
                    size_t child_index = grow_child_indices[id];

                    elements_list[child_index].width += grow_amount;
                    Clamp clamp = elements_list[id].size_config.width.clamp_val;

                    // cant use clamp_value helper here as we also want to remove
                    // the maximum grown element
                    if (clamp.max > clamp.min && elements_list[child_index].width > clamp.max) {
                        extra_width += elements_list[child_index].width - clamp.max;
                        elements_list[child_index].width = clamp.max;

                        grow_child_indices.erase(grow_child_indices.begin() + id);
                        id -= 1;
                        index -= 1;
                    }
                }

                if (extra_width == 0) {
                    break;
                }
            }
        }

        while (extra_width > 0) {
            uint32_t grow_amount = extra_width / grow_child_indices.size();

            // Something about integer-size is that you can have this scenario...
            if (grow_amount == 0) {
                break;
            }

            for (size_t id = 0; id < grow_child_indices.size(); id++) {
                size_t child_index = grow_child_indices[id];

                elements_list[child_index].width += grow_amount;
                extra_width -= grow_amount;

                Clamp clamp = elements_list[child_index].size_config.width.clamp_val;

                if (clamp.max > clamp.min && elements_list[child_index].width > clamp.max) {
                    extra_width += elements_list[child_index].width - clamp.max;
                    elements_list[child_index].width = clamp.max;
                    
                    grow_child_indices.erase(grow_child_indices.begin() + id);
                    id -= 1;
                }
            }
        }
    }
}

} // namespace agt::ui
