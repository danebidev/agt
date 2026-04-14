#pragma once

#include "agt/ui/utils.hpp"
#include <cmath>
#include <cstdint>
#include <glm/ext/vector_float3.hpp>
#include <vector>

namespace agt::ui {

using Color = glm::vec3;

struct Cursor {
    uint32_t x;
    uint32_t y;
};

struct Padding {
    uint32_t top;
    uint32_t right;
    uint32_t bottom;
    uint32_t left;
};

struct ElementSize {
    enum { FIXED, FIT } size_type;
    union {
        uint32_t int_val;
        float_t float_val;
    };

    static constexpr ElementSize fixed(uint32_t constraint) {
        return {.size_type = ElementSize::FIXED,
                .int_val = constraint};
    }

    static constexpr ElementSize fit() {
        return {.size_type = ElementSize::FIT};
    }
};

enum LayoutDirection {
    COLUMN,
    ROW
};

struct ElementConfig {
    ElementSize width = ElementSize::fit(), height = ElementSize::fit();
    LayoutDirection direction = LayoutDirection::ROW;
    Padding padding = {0, 0, 0, 0};
    uint32_t gap = 0;
    Color color = {255, 255, 255};
    std::vector<ElementConfig> children = {};
};


// Internal element data for layout/draw
struct Element {
    std::vector<std::vector<Element>::size_type> children_indices = {};
    uint32_t width = 0, height = 0;

    struct {ElementSize width; ElementSize height;} size_config;
    LayoutDirection direction;
    Padding padding;
    uint32_t gap;
    Color color;

    void draw(Cursor cursor, Data& data, std::vector<Element> &element_list);
};

} // namespace agt::ui
