#pragma once

#include "agt/ui/element.hpp"
#include "agt/ui/layout_context.hpp"
#include <memory>
#include <vector>

namespace agt::ui {

struct WidgetState {
    virtual ~WidgetState() = default;

    ElementPosition position = ElementPosition::flow();
    ElementSize width = ElementSize::fit();
    ElementSize height = ElementSize::fit();
    Padding padding = {0, 0, 0, 0};
    std::optional<Color> background = std::nullopt;
    float gap = 0;
    Alignment align_x = Alignment::BEGIN;
    Alignment align_y = Alignment::BEGIN;

    MouseCallback on_mouse_down = nullptr;
    MouseCallback on_mouse_up = nullptr;
    MouseMotionCallback on_mouse_move = nullptr;
    KeyCallback on_key_down = nullptr;
    KeyCallback on_key_up = nullptr;
    TextCallback on_text = nullptr;
    HoverCallback on_hover = nullptr;
    ClickCallback on_click = nullptr;
    bool grabs_keyboard = false;

    virtual ElementConfig generate_config() const = 0;

protected:
    void apply_base_config(ElementConfig& cfg) const {
        cfg.position = position;
        cfg.width = width;
        cfg.height = height;
        cfg.padding = padding;
        cfg.background = background;
        cfg.gap = gap;
        cfg.align_x = align_x;
        cfg.align_y = align_y;
        cfg.on_mouse_down = on_mouse_down;
        cfg.on_mouse_up = on_mouse_up;
        cfg.on_mouse_move = on_mouse_move;
        cfg.on_key_down = on_key_down;
        cfg.on_key_up = on_key_up;
        cfg.on_text = on_text;
        cfg.on_hover = on_hover;
        cfg.on_click = on_click;
        cfg.grabs_keyboard = grabs_keyboard;
    }
};

using WidgetPtr = std::shared_ptr<WidgetState>;

template <typename Derived, typename State>
class WidgetHandle {
protected:
    std::shared_ptr<State> state;

public:
    WidgetHandle(std::shared_ptr<State> s) : state(std::move(s)) {}
    WidgetHandle() = default;

    Derived& position(ElementPosition p) { state->position = p; return static_cast<Derived&>(*this); }

    Derived& width(ElementSize s) { state->width = s; return static_cast<Derived&>(*this); }
    Derived& width(float f) { state->width = ElementSize::fixed(f); return static_cast<Derived&>(*this); }
    Derived& width_percent(float p) { state->width = ElementSize::percent({0, 0, p}); return static_cast<Derived&>(*this); }
    Derived& grow_x() { state->width = ElementSize::grow(); return static_cast<Derived&>(*this); }
    Derived& fit_x() { state->width = ElementSize::fit(); return static_cast<Derived&>(*this); }

    Derived& height(ElementSize s) { state->height = s; return static_cast<Derived&>(*this); }
    Derived& height(float f) { state->height = ElementSize::fixed(f); return static_cast<Derived&>(*this); }
    Derived& height_percent(float p) { state->height = ElementSize::percent({0, 0, p}); return static_cast<Derived&>(*this); }
    Derived& grow_y() { state->height = ElementSize::grow(); return static_cast<Derived&>(*this); }
    Derived& fit_y() { state->height = ElementSize::fit(); return static_cast<Derived&>(*this); }

    Derived& padding(Padding p) { state->padding = p; return static_cast<Derived&>(*this); }
    Derived& padding(float all) { state->padding = {all, all, all, all}; return static_cast<Derived&>(*this); }
    Derived& padding(float x, float y) { state->padding = {y, x, y, x}; return static_cast<Derived&>(*this); }

    Derived& background(Color c) { state->background = c; return static_cast<Derived&>(*this); }
    Derived& background(float r, float g, float b) { state->background = {r, g, b}; return static_cast<Derived&>(*this); }

    Derived& gap(float g) { state->gap = g; return static_cast<Derived&>(*this); }
    Derived& align_x(Alignment a) { state->align_x = a; return static_cast<Derived&>(*this); }
    Derived& align_y(Alignment a) { state->align_y = a; return static_cast<Derived&>(*this); }

    Derived& on_mouse_down(MouseCallback cb) { state->on_mouse_down = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& on_mouse_up(MouseCallback cb) { state->on_mouse_up = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& on_mouse_move(MouseMotionCallback cb) { state->on_mouse_move = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& on_key_down(KeyCallback cb) { state->on_key_down = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& on_key_up(KeyCallback cb) { state->on_key_up = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& on_text(TextCallback cb) { state->on_text = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& on_hover(HoverCallback cb) { state->on_hover = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& on_click(ClickCallback cb) { state->on_click = std::move(cb); return static_cast<Derived&>(*this); }
    Derived& grabs_keyboard(bool g = true) { state->grabs_keyboard = g; return static_cast<Derived&>(*this); }

    ElementConfig generate_config() const { return state->generate_config(); }

    operator WidgetPtr() const { return state; }
    std::shared_ptr<State> get_state() const { return state; }
    bool valid() const { return state != nullptr; }
};

class Root {
    std::vector<WidgetPtr> children;

public:
    Root() = default;
    Root(std::initializer_list<WidgetPtr> list) : children(list) {}

    void add(WidgetPtr child) {
        children.push_back(std::move(child));
    }

    void clear() {
        children.clear();
    }

    void generate(LayoutContext& ctx) const {
        for (const auto& child : children) {
            ctx.add_element(child->generate_config());
        }
    }
};

} // namespace agt::ui
