#include "agt/ui/layout_context.hpp"
#include "agt/ui/element.hpp"

namespace agt::ui {

void LayoutContext::begin_layout() {
    element_stack.clear();
    post_order_element.clear();

    // Add implicit root element

    element_stack.push_back(Element{
        .width = width,
        .height = height,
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
    fit_element_height(post_order_element);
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
            .size_config = {.width = config.width, .height = config.height},
            .direction = config.direction,
            .padding = config.padding,
            .gap = config.gap,
            .color = config.color
        }
    );    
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

        default:
            break;
    }

    switch (current.size_config.height.size_type) {
        case ElementSize::FIXED: {
            current.height = current.size_config.height.int_val;
        }

        default:
            break;
    }

    post_order_element.push_back(current);
    parent.children_indices.push_back(post_order_element.size() - 1);
    element_stack.push_back(parent);
}

static void fit_element_width(std::vector<Element>& elements_list) {
    for (auto& element : elements_list) {
        if (element.size_config.width.size_type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::COLUMN) {
            // the loop add one extra gap, so a subtraction is needed here
            element.width = element.padding.left + element.padding.right - element.gap;

            for (auto& child_index : element.children_indices) {
                element.width += elements_list[child_index].width + element.gap;
            }

            continue;   
        }

        element.width = 0;

        for (auto& child_index : element.children_indices) {
            element.width = std::max(element.width, elements_list[child_index].width);
        }

        element.width += element.padding.left + element.padding.right;        
    }
}

static void fit_element_height(std::vector<Element>& elements_list) {
    for (auto& element : elements_list) {
        if (element.size_config.height.size_type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::ROW) {
            // the loop add one extra gap so we subtract to counteract
            element.height = element.padding.top + element.padding.bottom - element.gap;

            for (auto& child_index : element.children_indices) {
                element.height += elements_list[child_index].height + element.gap;
            }

            continue;
        }
        
        element.height = 0;

        for (auto& child_index : element.children_indices) {
            element.height = std::max(element.height, elements_list[child_index].height);
        }

        element.height += element.padding.top + element.padding.bottom;
    }
}

} // namespace agt::ui
