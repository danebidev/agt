#pragma once

#include "agt/ui/utils.hpp"
#include <agt/input/input.hpp>
#include <cstdint>
#include <glm/ext/vector_float3.hpp>
#include <optional>
#include <variant>
#include <vector>

namespace agt::ui {

using Color = glm::vec3;

struct Element;

typedef std::function<void(input::MouseButton)> MouseCallback;
typedef std::function<void(input::MouseMotion)> MouseMotionCallback;
typedef std::function<void(input::KeyEvent)> KeyCallback;
typedef std::function<void(const std::string&)> TextCallback;
typedef std::function<void(bool)> HoverCallback;
typedef std::function<void(input::MouseButton)> ClickCallback;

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
    float min = 0, max = 0;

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
    float min =  0, max = 0;
    float percent;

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

enum class AttachPoint {
    TOP_LEFT = 0,
    TOP_CENTER = 1,
    TOP_RIGHT = 2,
    CENTER_LEFT = 3,
    CENTER = 4,
    CENTER_RIGHT = 5,
    BOTTOM_LEFT = 6,
    BOTTOM_CENTER = 7,
    BOTTOM_RIGHT = 8
};

struct AttachConfig {
    // TODO allow setting this
    // Right now we simply force this to be parent id.
    size_t id;
    // attach the child point to the parent point
    // default to bottom right/top left pair
    AttachPoint parent, child;
};

struct ElementPosition {
    enum { FLOW, ATTACH_PARENT, ABSOLUTE } type;
    // z_index 0 is reserved.
    size_t z_index;
    union {
        AttachConfig attach;
        Cursor position;
    };

    static constexpr ElementPosition flow() {
        return {.type = ElementPosition::FLOW, .z_index = 0, .position = {0, 0}};
    }

    static constexpr ElementPosition attach_parent(
        size_t z_index, AttachPoint parent, AttachPoint child
    ) {
        return {
            .type = ElementPosition::ATTACH_PARENT,
            .z_index = z_index,
            .attach = {
                .id = 0,
                .parent = parent,
                .child = child,
            }
        };
    }

    static constexpr ElementPosition absolute(size_t z_index, Cursor position) {
        return {
            .type = ElementPosition::ABSOLUTE,
            .z_index = z_index,
            .position = position
        };
    }
};

enum class LayoutDirection {
    COLUMN = 0,
    ROW = 1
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

enum class Alignment {
    BEGIN = 0,
    CENTER = 1,
    END = 2,
};

struct TextConfig {
    // size_t / uint32_t font_id;
    // uint32_t font_size;
    // no support for color from backend yet
    // Color color;
    TextAlign alignment;  
};

struct TextData {
    std::string content;
    TextConfig config;

    TextData(std::string content, TextConfig config = {.alignment = TextAlign::LEFT}) : content(content), config(config) {}

  private:
    friend class LayoutContext;
    friend class Element;
    std::vector<LineInfo> line_info = {};
};

typedef std::function<void(Data&, const Element*)> CustomData;

typedef std::variant<std::monostate, TextData, CustomData> ElementData;

struct ElementConfig {
    ElementPosition position;
    ElementSize width = ElementSize::fit(), height = ElementSize::fit();
    LayoutDirection direction = LayoutDirection::ROW;
    Alignment align_x = Alignment::BEGIN, align_y = Alignment::BEGIN;
    Padding padding = {0, 0, 0, 0};
    float gap = 0;
    std::optional<Color> background = std::nullopt;
    ElementData data = {};
    std::vector<ElementConfig> children = {};

    bool grabs_keyboard = false;

    MouseCallback on_mouse_down = nullptr;
    MouseCallback on_mouse_up = nullptr;
    MouseMotionCallback on_mouse_move = nullptr;
    KeyCallback on_key_down = nullptr;
    KeyCallback on_key_up = nullptr;
    TextCallback on_text = nullptr;
    HoverCallback on_hover = nullptr;
    ClickCallback on_click = nullptr;
};

// Internal element data for layout/draw
// maybe emit a smaller draw-only version?
// x, y, width, height, background, data
struct Element {
    // FIXME since minval is not used during layout/draw can it be shaved off the struct?
    size_t id;
    size_t parent_id;
    ElementPosition position;
    const ElementSize width_config = ElementSize::fit(), height_config = ElementSize::fit();

    float x = 0, y = 0, width = 0, height = 0;
    const LayoutDirection direction;
    const Alignment align_x, align_y;
    const Padding padding;
    const float gap;
    const std::optional<Color> background;
    ElementData data;
    ElementSlice children_slice;

    bool grabs_keyboard = false;

    MouseCallback on_mouse_down = nullptr;
    MouseCallback on_mouse_up = nullptr;
    MouseMotionCallback on_mouse_move = nullptr;
    KeyCallback on_key_down = nullptr;
    KeyCallback on_key_up = nullptr;
    TextCallback on_text = nullptr;
    HoverCallback on_hover = nullptr;
    ClickCallback on_click = nullptr;

    void draw(Data& data) const;
    void set_width(float width);
    void set_height(float height);

  private:
    void draw_text(Data& data, const TextData payload) const;
};

} // namespace agt::ui
