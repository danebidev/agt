#pragma once

#include "agt/ui/utils.hpp"
#include <cstdint>
#include <glm/ext/vector_float3.hpp>
#include <variant>
#include <vector>

namespace agt::ui {

using Color = glm::vec3;

struct Element;

struct Cursor {
    float x;
    float y;
};

struct Padding {
    float top;
    float right;
    float bottom;
    float left;
};

struct Clamp {
    const float min = 0, max = 0;

    constexpr float clamp(float value) const {
        // std::clamp UB if max <= min
        // we define that case as only clamp min
        if (max <= min) {
            return std::max(min, value);
        }

        return std::min(std::max(min, value), max);
    }
};

struct ClampPercent {
    const float min =  0, max = 0;
    const float percent;

    constexpr float apply(float value) const {       
        if (max <= min) {
            return std::max(min, value * percent);
        }

        return std::min(std::max(min, value * percent), max);
    }
};

struct ElementSize {
    enum { FIXED, FIT, GROW, PERCENT } type;
    union {
        float fixed_val;
        Clamp clamp_val;
        ClampPercent percent_val;
    };

    static constexpr ElementSize fixed(float constraint) {
        return {.type = ElementSize::FIXED,
                .fixed_val = constraint};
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

enum class LayoutDirection {
    COLUMN,
    ROW
};

// TODO bump to enum class and static cast back to number?
enum Alignment {
    BEGIN = 0,
    CENTER = 1,
    END = 2
};

struct LineInfo {
    const size_t limit;
    const uint32_t width;
};

enum class TextAlign {
    LEFT = 0,
    CENTER = 1,
    RIGHT = 2
};

struct TextConfig {
    // size_t / uint32_t font_id;
    // uint32_t font_size;
    // no support for color from backend yet
    // Color color;
    TextAlign alignment;  
};

struct TextData {
    const std::string content;
    const TextConfig config;

    TextData(std::string content, TextConfig config) : content(content), config(config) {}

  private:
    friend class LayoutContext, class Element;
    std::vector<LineInfo> line_info = {};
};

typedef std::function<void(Cursor, Data&, const Element*)> CustomData;

typedef std::variant<std::monostate, TextData, CustomData> ElementData;

struct ElementConfig {
    ElementSize width = ElementSize::fit(), height = ElementSize::fit();
    LayoutDirection direction = LayoutDirection::ROW;
    Alignment align_x = Alignment::BEGIN, align_y = Alignment::BEGIN;
    Padding padding = {0, 0, 0, 0};
    float gap = 0;
    Color background = {0, 0, 0};
    ElementData data = {};
    std::vector<ElementConfig> children = {};
};

// Internal element data for layout/draw
struct Element {
    const uint32_t id;
    // FIXME since minval is not used during layout/draw can it be shaved off the struct?
    const ElementSize width_config = ElementSize::fit(), height_config = ElementSize::fit();

    float width = 0, height = 0;
    const LayoutDirection direction;
    const Alignment align_x, align_y;
    const Padding padding;
    const float gap;
    const Color background;
    ElementData data;
    std::vector<size_t> children_indices = {};

    void draw(Cursor cursor, Data& data, const std::vector<Element>& element_list) const;
    void set_width(float width);
    void set_height(float height);

  private:
    void draw_text(Cursor cursor, Data& data, const TextData payload) const;
};

} // namespace agt::ui
