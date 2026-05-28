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
    struct Fixed { float value; };
    struct Fit { Clamp constraint; };
    struct Grow { Clamp constraint; };
    struct Percent { ClampPercent constraint; };

    std::variant<Fixed, Fit, Grow, Percent> value;

    static constexpr ElementSize fixed(float val) {
        return { .value = Fixed{val} };
    }

    static constexpr ElementSize fit(Clamp constraint = {0, 0}) {
        return { .value = Fit{constraint} };
    }

    static constexpr ElementSize grow(Clamp constraint = {0, 0}) {
        return { .value = Grow{constraint} };
    }

    static constexpr ElementSize percent(ClampPercent constraint = {0, 0, 0.5}) {
        return { .value = Percent{constraint} };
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
    uint32_t font_id = 0;
    uint32_t font_size = 24;
    TextAlign alignment = TextAlign::LEFT;
};

struct TextData {
    std::string content;
    TextConfig config;

    TextData(std::string content, TextConfig config = {}) : content(content), config(config) {}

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
    bool clip = false;
    ElementData data = {};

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

inline bool operator==(const Padding& a, const Padding& b) {
    return a.top == b.top && a.right == b.right && a.bottom == b.bottom && a.left == b.left;
}

inline bool operator==(const Clamp& a, const Clamp& b) {
    return a.min == b.min && a.max == b.max;
}

inline bool operator==(const ClampPercent& a, const ClampPercent& b) {
    return a.min == b.min && a.max == b.max && a.percent == b.percent;
}

inline bool operator==(const ElementSize::Fixed& a, const ElementSize::Fixed& b) { return a.value == b.value; }
inline bool operator==(const ElementSize::Fit& a, const ElementSize::Fit& b) { return a.constraint.min == b.constraint.min && a.constraint.max == b.constraint.max; }
inline bool operator==(const ElementSize::Grow& a, const ElementSize::Grow& b) { return a.constraint.min == b.constraint.min && a.constraint.max == b.constraint.max; }
inline bool operator==(const ElementSize::Percent& a, const ElementSize::Percent& b) { return a.constraint.min == b.constraint.min && a.constraint.max == b.constraint.max && a.constraint.percent == b.constraint.percent; }

inline bool operator==(const ElementSize& a, const ElementSize& b) {
    return a.value == b.value;
}

inline bool operator==(const AttachConfig& a, const AttachConfig& b) {
    return a.id == b.id && a.parent == b.parent && a.child == b.child;
}

inline bool operator==(const ElementPosition& a, const ElementPosition& b) {
    if (a.type != b.type || a.z_index != b.z_index)
        return false;
    if (a.type == ElementPosition::ATTACH_PARENT)
        return a.attach.id == b.attach.id && a.attach.parent == b.attach.parent && a.attach.child == b.attach.child;
    else if (a.type == ElementPosition::ABSOLUTE)
        return a.position.x == b.position.x && a.position.y == b.position.y;
    return true;
}

inline bool operator==(const TextConfig& a, const TextConfig& b) {
    return a.font_id == b.font_id && a.font_size == b.font_size && a.alignment == b.alignment;
}

inline bool operator==(const LineInfo& a, const LineInfo& b) {
    return a.limit == b.limit && a.width == b.width;
}

inline bool operator==(const TextData& a, const TextData& b) {
    return a.content == b.content && a.config == b.config && a.line_info == b.line_info;
}

inline bool operator==(const CustomData&, const CustomData&) { return false; }

inline bool operator==(const ElementSlice& a, const ElementSlice& b) {
    return a.offset == b.offset && a.length == b.length;
}

// Internal element data for layout/draw
// maybe emit a smaller draw-only version?
// x, y, width, height, background, data
struct Element {
    // FIXME since minval is not used during layout/draw can it be shaved off the struct?
    size_t id;
    size_t parent_id;
    ElementPosition position;
    ElementSize width_config = ElementSize::fit(), height_config = ElementSize::fit();

    float x = 0, y = 0, width = 0, height = 0;
    LayoutDirection direction = LayoutDirection::ROW;
    Alignment align_x = Alignment::BEGIN, align_y = Alignment::BEGIN;
    Padding padding = {0, 0, 0, 0};
    float gap = 0;
    std::optional<Color> background = std::nullopt;
    bool clip = false;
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

    bool operator==(const Element& other) const {
        return id == other.id &&
               parent_id == other.parent_id &&
               position == other.position &&
               width_config == other.width_config &&
               height_config == other.height_config &&
               x == other.x && y == other.y &&
               width == other.width && height == other.height &&
               direction == other.direction &&
               align_x == other.align_x && align_y == other.align_y &&
               padding == other.padding &&
               gap == other.gap &&
               background == other.background &&
               clip == other.clip &&
               data == other.data &&
               children_slice == other.children_slice;
    }

  private:
    void draw_text(Data& data, const TextData payload) const;
};

} // namespace agt::ui
