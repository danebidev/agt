#pragma once

#include "agt/ui/utils.hpp"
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

struct Clamp {
    uint32_t min = 0, max = 0;

    constexpr uint32_t clamp(uint32_t value) const {
        // std::clamp UB if max <= min
        // we define that case as only clamp min
        if (max <= min) {
            return std::max(min, value);
        }

        return std::min(std::max(min, value), max);
    }
};

struct ClampPercent {
    uint32_t min =  0, max = 0;
    float_t percent;

    constexpr uint32_t apply(uint32_t value) const {       
        if (max <= min) {
            return std::max(min, (uint32_t) (value * percent));
        }

        return std::min(std::max(min, (uint32_t) (value * percent)), max);
    }
};

struct ElementSize {
    enum { FIXED, FIT, GROW, PERCENT } type;
    union {
        uint32_t int_val;
        Clamp clamp_val;
        ClampPercent percent_val;
    };

    static constexpr ElementSize fixed(uint32_t constraint) {
        return {.type = ElementSize::FIXED,
                .int_val = constraint};
    }

    static constexpr ElementSize fit(Clamp constraint = {0, 0}) {
        return {.type = ElementSize::FIT,
                .clamp_val = constraint};
    }

    static constexpr ElementSize grow(Clamp constraint = {0, 0}) {
        return {.type = ElementSize::GROW,
                .clamp_val = constraint};
    }

    static constexpr ElementSize percent(ClampPercent constraint = {0, 0, 0.5}) {
        return {.type = ElementSize::PERCENT,
                .percent_val = constraint};
    }
};

enum LayoutDirection {
    COLUMN,
    ROW
};

enum Alignment {
    BEGIN = 0,
    CENTER = 1,
    END = 2
};

struct ElementConfig {
    ElementSize width = ElementSize::fit(), height = ElementSize::fit();
    LayoutDirection direction = LayoutDirection::ROW;
    Alignment align_x = Alignment::BEGIN, align_y = Alignment::BEGIN;
    Padding padding = {0, 0, 0, 0};
    uint32_t gap = 0;
    Color color = {255, 255, 255};
    std::vector<ElementConfig> children = {};
};


// Internal element data for layout/draw
struct Element {
    uint32_t id;
    // FIXME since minval is not used during layout/draw can it be shaved off the struct?
    ElementSize width_config = ElementSize::fit(), height_config = ElementSize::fit();

    uint32_t width = 0, height = 0;
    LayoutDirection direction;
    Alignment align_x, align_y;
    Padding padding;
    uint32_t gap;
    Color color;
    std::vector<size_t> children_indices = {};

    void draw(Cursor cursor, Data& data, std::vector<Element>& element_list) const;
    void set_width(uint32_t width);
    void set_height(uint32_t height);
};

} // namespace agt::ui
