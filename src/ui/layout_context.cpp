#include "agt/ui/layout_context.hpp"
#include "agt/ui/element.hpp"
#include <algorithm>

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

        default:
            break;
    }

    switch (config.height.type) {
        case ElementSize::FIXED: {
            element.height = config.height.int_val;
        }

        case ElementSize::GROW: {
            element.height = config.height.clamp_val.min;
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
            element.height = element.padding.top + element.padding.bottom - element.gap;

            for (auto child_index : element.children_indices) {
                element.height += element_list[child_index].height + element.gap;
            }

            element.height = clamp(element.height, element.height_config.clamp_val);
            continue;
        }
        
        element.height = 0;

        for (auto child_index : element.children_indices) {
            element.height = std::max(element.height, element_list[child_index].height);
        }

        element.height += element.padding.top + element.padding.bottom;
        element.height = clamp(element.height, element.height_config.clamp_val);
    }
}

void LayoutContext::fit_width() {
    for (auto& element : element_list) {      
        if (element.width_config.type != ElementSize::FIT) { continue; }

        if (element.direction == LayoutDirection::COLUMN) {
            // the loop add one extra gap, so a subtraction is needed here
            element.width = element.padding.left + element.padding.right - element.gap;

            for (auto child_index : element.children_indices) {
                element.width += element_list[child_index].width + element.gap;
            }

            element.width = clamp(element.width, element.width_config.clamp_val);
            continue;
        }

        element.width = 0;

        for (auto child_index : element.children_indices) {
            element.width = std::max(element.width, element_list[child_index].width);
        }

        element.width += element.padding.left + element.padding.right;
        element.width = clamp(element.width, element.width_config.clamp_val);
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

        uint32_t extra_height = element.height - element.padding.top - element.padding.bottom;

        if (element.direction == LayoutDirection::COLUMN) {
            // Column layout so just make grow span the element
            for (auto child_index : element.children_indices) {
                if (element_list[child_index].height_config.type != ElementSize::GROW) {
                    continue;
                }

                element_list[child_index].height = clamp(
                    extra_height, element_list[child_index].height_config.clamp_val
                ); 
            }

            continue;
        }

        // Row layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        extra_height += element.gap;

        std::vector<size_t> grow_child_ref;
        grow_child_ref.reserve(element.children_indices.size());

        for (auto child_index : element.children_indices) {
            extra_height -= element_list[child_index].height + element.gap;

            if (element_list[child_index].height_config.type == ElementSize::GROW) {
                grow_child_ref.push_back(child_index);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (extra_height <= 0 || grow_child_ref.size() == 0) {
            continue;
        }

        std::sort(grow_child_ref.begin(), grow_child_ref.end(), [this](size_t a, size_t b) {
            return element_list[a].height < element_list[b].height;           
        });

        // Share the grow value based on size
        size_t cr_index = 1;
        uint32_t grow_amount = 0;

        while (extra_height > 0) {
            if (cr_index >= grow_child_ref.size() || grow_child_ref.size() == 1) {
                grow_amount = extra_height / grow_child_ref.size();
            }
            else {
                size_t a = grow_child_ref[cr_index], b = grow_child_ref[cr_index - 1];

                if (element_list[a].height <= element_list[b].height) {
                    cr_index += 1;
                    continue;
                }

                grow_amount = std::min(
                    element_list[a].height - element_list[b].height,
                    extra_height / (uint32_t) cr_index
                );
            }
           
            // No longer possible to offer any extra space.
            if (grow_amount <= 0) {
                break;
            }
            
            // Has to remove element mid-iteration so cannot use range/iterator
            for (auto ref_index = 0; ref_index < cr_index; ++ref_index) {
                size_t child_index = grow_child_ref[ref_index];

                element_list[child_index].height += grow_amount;
                extra_height -= grow_amount;

                uint32_t clamped_height =
                    clamp(element_list[child_index].height,
                          element_list[child_index].height_config.clamp_val);

                if (element_list[child_index].height > clamped_height) {
                    extra_height += element_list[child_index].height - clamped_height;

                    grow_child_ref.erase(grow_child_ref.begin() + ref_index);
                    ref_index -= 1;
                    cr_index -= 1;
                }

                element_list[child_index].height = clamped_height;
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

        uint32_t extra_width = element.width - element.padding.left - element.padding.right;

        if (element.direction == LayoutDirection::ROW) {
            // Row layout so just make grow span the element
            for (auto child_index : element.children_indices) {
                if (element_list[child_index].width_config.type != ElementSize::GROW) {
                    continue;
                }

                element_list[child_index].width = clamp(
                    extra_width, element_list[child_index].width_config.clamp_val
                );
            }

            continue;
        }

        // Column layout; calculate remaining size.
        // Add one extra gap to offset the extra removed gap in loop
        extra_width += element.gap;

        std::vector<size_t> grow_child_ref;
        grow_child_ref.reserve(element.children_indices.size());

        for (auto child_index : element.children_indices) {
            extra_width -= element_list[child_index].width + element.gap;

            if (element_list[child_index].width_config.type == ElementSize::GROW) {
                grow_child_ref.push_back(child_index);
            }
        }

        // Shrinking is not possible since everything start at min_size.
        if (extra_width <= 0 || grow_child_ref.size() == 0) {
            continue;
        }

        std::sort(grow_child_ref.begin(), grow_child_ref.end(), [this](size_t a, size_t b) {
            return element_list[a].width < element_list[b].width;              
        });

        // Share the grow value based on width
        size_t cr_index = 1;
        uint32_t grow_amount = 0;

        while (extra_width > 0) {
            if (cr_index >= grow_child_ref.size() || grow_child_ref.size() == 1) {
                grow_amount = extra_width / grow_child_ref.size();
            }
            else {
                size_t a = grow_child_ref[cr_index], b = grow_child_ref[cr_index - 1];

                if (element_list[a].width <= element_list[b].width) {
                    cr_index += 1;
                    continue;
                }

                grow_amount = std::min(
                    element_list[a].width - element_list[b].width,
                    extra_width / (uint32_t) cr_index
                );
            }

            // No longer possible to offer any extra space.
            if (grow_amount <= 0) {
                break;
            }

            // Has to remove element mid-iteration so cannot use range/iterator
            for (auto ref_index = 0; ref_index < cr_index; ++ref_index) {
                size_t child_index = grow_child_ref[ref_index];

                element_list[child_index].width += grow_amount;
                extra_width -= grow_amount;

                uint32_t clamped_width =
                    clamp(element_list[child_index].width,
                          element_list[child_index].width_config.clamp_val);

                if (element_list[child_index].width > clamped_width) {
                    extra_width += element_list[child_index].width - clamped_width;

                    grow_child_ref.erase(grow_child_ref.begin() + ref_index);
                    ref_index -= 1;
                    cr_index -= 1;
                }

                element_list[child_index].width = clamped_width;
            }
        }
    }
}

// -------

static uint32_t clamp(uint32_t value, Clamp clamp) {
    // ignore invalid max value
    if (clamp.max <= clamp.min) {
        return std::max(value, clamp.min);
    }
     
    return std::min(std::max(value, clamp.min), clamp.max);
}

} // namespace agt::ui
