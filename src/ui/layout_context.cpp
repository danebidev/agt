#include "agt/ui/layout_context.hpp"
#include "agt/ui/element.hpp"
#include <algorithm>
#include <cassert>

namespace agt::ui {

void LayoutContext::begin_layout() {
    stack.clear();
    element_list.clear();
    max_id = 1;

    stack.push_back(Element{
        .id = 0,
        .width_config = ElementSize::fixed(width),
        .height_config = ElementSize::fixed(height),
        .width = width,
        .height = height,
        .color = background,
    });
}

void LayoutContext::end_layout() {
    // Put the root element on the element list
    element_list.push_back(stack.back());

    fit_width();
    grow_width();
    fit_height();
    grow_height();
}

void LayoutContext::draw(Data& data) {
    element_list.back().draw({0, 0}, data, element_list);
}

void LayoutContext::add_element(ElementConfig config) {
    open_element(config);
    for (auto& children : config.children) { add_element(children); }
    close_element();
}

void LayoutContext::open_element(ElementConfig config) {
    Element element = Element {
        .id = max_id,
        .width_config = config.width,
        .height_config = config.height,
        .direction = config.direction,
        .align_x = config.align_x,
        .align_y = config.align_y,
        .padding = config.padding,
        .gap = config.gap,        
        .color = config.color,
    };

    max_id += 1;

    switch (config.width.type) {
        case ElementSize::FIXED: {
            element.width = config.width.int_val;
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
            element.height = config.height.int_val;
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

    stack.push_back(element);
}

void LayoutContext::close_element() {
    // Stack top = the element opened;
    // Stack next-top = parent of the opened element;
    element_list.push_back(std::move(stack.back()));
    stack.pop_back();

    stack.back().children_indices.push_back(element_list.size() - 1);
}

void LayoutContext::fit_height() {
    for (auto& element : element_list) {
        if (element.height_config.type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::ROW) {
            // the loop add one extra gap so we subtract to counteract
            uint32_t height = element.padding.top + element.padding.bottom - element.gap;

            // Fitting to percent sizing is kinda like so:
            // (1 - total_percent) * height = total_child_height
            float total_percent = 0;
            uint32_t child_size = 0;

            for (auto child_index : element.children_indices) {
                if (element_list[child_index].height_config.type
                    == ElementSize::PERCENT) {
                    total_percent +=
                        element_list[child_index].height_config.percent_val.percent;
                }
                else {
                    child_size += element_list[child_index].height;
                }

                height += element.gap;
            }

            // if total_percent == 1 (which implies no other child having a concrete size)
            // all height is valid solution, so we assert that out.
            // Note that for these case, I'd recommend a concrete-sized parent
            // ie. Grow, Fixed, Percent (it's solved parent->child so will have
            // concrete size)
            assert(total_percent < 1);
            element.set_height(height + child_size / ( 1-total_percent ));
            continue;
        }
        
        uint32_t max_height = 0;

        for (auto child_index : element.children_indices) {
            max_height = std::max(max_height, element_list[child_index].height);
        }

        max_height += element.padding.top + element.padding.bottom;
        element.set_height(max_height);
    }
}

void LayoutContext::fit_width() {
    for (auto& element : element_list) {      
        if (element.width_config.type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::COLUMN) {
            // the loop add one extra gap, so a subtraction is needed here
            uint32_t width = element.padding.left + element.padding.right - element.gap;

            float total_percent = 0;
            uint32_t child_size = 0;

            for (auto child_index : element.children_indices) {
                if (element_list[child_index].width_config.type
                    == ElementSize::PERCENT) {
                    total_percent +=
                        element_list[child_index].width_config.percent_val.percent;
                }
                else {
                    child_size += element_list[child_index].width;
                }

                width += element.gap;
            }

            assert(total_percent < 1);
            element.set_width(width + child_size / (1 - total_percent));
            continue;
        }

        uint32_t max_width = 0;
        
        for (auto child_index : element.children_indices) {
            max_width = std::max(max_width, element_list[child_index].width);
        }

        max_width += element.padding.left + element.padding.right;
        element.set_width(max_width);
    }
}

void LayoutContext::grow_height() {
    // Size the children from their parent
    auto end = element_list.rend();
    for (auto it = element_list.rbegin(); it != end; ++it) {
        auto& element = *it;

        if (element.children_indices.size() == 0) {
            continue;
        }

        uint32_t content_height = element.height - element.padding.top - element.padding.bottom;
        uint32_t child_height = content_height
                                - (element.children_indices.size() - 1) * element.gap;

        // Percent sizing go here, as if the parent is grow, it must have been grown
        // by their grandparent.
        for (auto child_index : element.children_indices) {
            if (element_list[child_index].height_config.type != ElementSize::PERCENT) {
                continue;
            }

            element_list[child_index].set_height(child_height);
        }

        if (element.direction == LayoutDirection::COLUMN) {
            // Column layout so just make grow span the element
            for (auto child_index : element.children_indices) {
                if (element_list[child_index].height_config.type != ElementSize::GROW) {
                    continue;
                }

                element_list[child_index].set_height(content_height);
            }

            continue;
        }

        // Row layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        content_height += element.gap;

        std::vector<size_t> grow_child_ref;
        grow_child_ref.reserve(element.children_indices.size());

        for (auto child_index : element.children_indices) {
            content_height -= element_list[child_index].height + element.gap;

            if (element_list[child_index].height_config.type == ElementSize::GROW) {
                grow_child_ref.push_back(child_index);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (content_height <= 0 || grow_child_ref.size() == 0) {
            continue;
        }

        std::sort(grow_child_ref.begin(), grow_child_ref.end(), [this](size_t a, size_t b) {
            return element_list[a].height < element_list[b].height;           
        });

        // Share the grow value based on size
        size_t cr_index = 1;
        uint32_t grow_amount = 0;

        while (content_height > 0 && grow_child_ref.size() > 0) {
            if (cr_index >= grow_child_ref.size() || grow_child_ref.size() == 1) {
                grow_amount = content_height / grow_child_ref.size();
            }
            else {
                size_t a = grow_child_ref[cr_index], b = grow_child_ref[cr_index - 1];

                if (element_list[a].height <= element_list[b].height) {
                    cr_index += 1;
                    continue;
                }

                grow_amount = std::min(
                    element_list[a].height - element_list[b].height,
                    content_height / (uint32_t) cr_index
                );
            }
           
            // No longer possible to offer any extra space.
            if (grow_amount <= 0) {
                break;
            }
            
            // Has to remove element mid-iteration so cannot use range/iterator
            for (auto ref_index = 0; ref_index < cr_index; ++ref_index) {
                size_t child_index = grow_child_ref[ref_index];

                uint32_t expected_height = element_list[child_index].height + grow_amount;

                element_list[child_index].set_height(
                    element_list[child_index].height + grow_amount    
                );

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
    auto end = element_list.rend();
    for (auto it = element_list.rbegin(); it != end; ++it) {
        auto& element = *it;

        if (element.children_indices.size() == 0) {
            continue;
        }

        uint32_t content_width = element.width - element.padding.left - element.padding.right;
        uint32_t child_width = content_width
                                - (element.children_indices.size() - 1) * element.gap;

        // Percent sizing go here, as if the parent is grow, it must have been grown
        // by their grandparent.
        for (auto child_index : element.children_indices) {
            if (element_list[child_index].width_config.type != ElementSize::PERCENT) {
                continue;
            }

            element_list[child_index].set_width(child_width);
        }

        if (element.direction == LayoutDirection::ROW) {
            // Row layout so just make grow span the element
            for (auto child_index : element.children_indices) {
                if (element_list[child_index].width_config.type != ElementSize::GROW) {
                    continue;
                }

                element_list[child_index].set_width(content_width);
            }

            continue;
        }

        // Column layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        content_width += element.gap;

        std::vector<size_t> grow_child_ref;
        grow_child_ref.reserve(element.children_indices.size());

        for (auto child_index : element.children_indices) {
            content_width -= element_list[child_index].width + element.gap;

            if (element_list[child_index].width_config.type == ElementSize::GROW) {
                grow_child_ref.push_back(child_index);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (content_width <= 0 || grow_child_ref.size() == 0) {
            continue;
        }

        std::sort(grow_child_ref.begin(), grow_child_ref.end(), [this](size_t a, size_t b) {
            return element_list[a].width < element_list[b].width;              
        });

        // Share the grow value based on width
        size_t cr_index = 1;
        uint32_t grow_amount = 0;

        while (content_width > 0 && grow_child_ref.size() > 0) {
            if (cr_index >= grow_child_ref.size() || grow_child_ref.size() == 1) {
                grow_amount = content_width / grow_child_ref.size();
            }
            else {
                size_t a = grow_child_ref[cr_index], b = grow_child_ref[cr_index - 1];

                if (element_list[a].width <= element_list[b].width) {
                    cr_index += 1;
                    continue;
                }

                grow_amount = std::min(
                    element_list[a].width - element_list[b].width,
                    content_width / (uint32_t) cr_index
                );
            }

            // No longer possible to offer any extra space.
            if (grow_amount <= 0) {
                break;
            }

            // Has to remove element mid-iteration so cannot use range/iterator
            for (auto ref_index = 0; ref_index < cr_index; ++ref_index) {
                size_t child_index = grow_child_ref[ref_index];

                uint32_t expected_width = element_list[child_index].width + grow_amount;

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

} // namespace agt::ui
