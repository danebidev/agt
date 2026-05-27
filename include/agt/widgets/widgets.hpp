#pragma once

#include "agt/ui/element.hpp"
#include "agt/ui/layout_context.hpp"
#include <memory>
#include <vector>

#include <utility>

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
    bool clip = false;

    MouseCallback on_mouse_down = nullptr;
    MouseCallback on_mouse_up = nullptr;
    MouseMotionCallback on_mouse_move = nullptr;
    KeyCallback on_key_down = nullptr;
    KeyCallback on_key_up = nullptr;
    TextCallback on_text = nullptr;
    HoverCallback on_hover = nullptr;
    ClickCallback on_click = nullptr;
    bool grabs_keyboard = false;

    virtual void generate_ui(LayoutContext& ctx) const = 0;

protected:
    ElementConfig get_base_config() const {
        ElementConfig cfg;
        cfg.position = position;
        cfg.width = width;
        cfg.height = height;
        cfg.padding = padding;
        cfg.background = background;
        cfg.gap = gap;
        cfg.align_x = align_x;
        cfg.align_y = align_y;
        cfg.clip = clip;
        cfg.on_mouse_down = on_mouse_down;
        cfg.on_mouse_up = on_mouse_up;
        cfg.on_mouse_move = on_mouse_move;
        cfg.on_key_down = on_key_down;
        cfg.on_key_up = on_key_up;
        cfg.on_text = on_text;
        cfg.on_hover = on_hover;
        cfg.on_click = on_click;
        cfg.grabs_keyboard = grabs_keyboard;
        return cfg;
    }
};

using WidgetPtr = std::shared_ptr<WidgetState>;

template <typename State>
class WidgetHandle {
protected:
    std::shared_ptr<State> state;

public:
    WidgetHandle(std::shared_ptr<State> s) : state(std::move(s)) {}
    WidgetHandle() = default;

    template <typename Self>
    Self&& position(this Self&& self, ElementPosition p) { self.state->position = p; return std::forward<Self>(self); }

    template <typename Self>
    Self&& width(this Self&& self, ElementSize s) { self.state->width = s; return std::forward<Self>(self); }
    template <typename Self>
    Self&& width(this Self&& self, float f) { self.state->width = ElementSize::fixed(f); return std::forward<Self>(self); }
    template <typename Self>
    Self&& width_percent(this Self&& self, float p) { self.state->width = ElementSize::percent({0, 0, p}); return std::forward<Self>(self); }
    template <typename Self>
    Self&& grow_x(this Self&& self) { self.state->width = ElementSize::grow(); return std::forward<Self>(self); }
    template <typename Self>
    Self&& fit_x(this Self&& self) { self.state->width = ElementSize::fit(); return std::forward<Self>(self); }

    template <typename Self>
    Self&& height(this Self&& self, ElementSize s) { self.state->height = s; return std::forward<Self>(self); }
    template <typename Self>
    Self&& height(this Self&& self, float f) { self.state->height = ElementSize::fixed(f); return std::forward<Self>(self); }
    template <typename Self>
    Self&& height_percent(this Self&& self, float p) { self.state->height = ElementSize::percent({0, 0, p}); return std::forward<Self>(self); }
    template <typename Self>
    Self&& grow_y(this Self&& self) { self.state->height = ElementSize::grow(); return std::forward<Self>(self); }
    template <typename Self>
    Self&& fit_y(this Self&& self) { self.state->height = ElementSize::fit(); return std::forward<Self>(self); }

    template <typename Self>
    Self&& padding(this Self&& self, Padding p) { self.state->padding = p; return std::forward<Self>(self); }
    template <typename Self>
    Self&& padding(this Self&& self, float all) { self.state->padding = {all, all, all, all}; return std::forward<Self>(self); }
    template <typename Self>
    Self&& padding(this Self&& self, float x, float y) { self.state->padding = {y, x, y, x}; return std::forward<Self>(self); }

    template <typename Self>
    Self&& background(this Self&& self, Color c) { self.state->background = c; return std::forward<Self>(self); }
    template <typename Self>
    Self&& background(this Self&& self, float r, float g, float b) { self.state->background = {r, g, b}; return std::forward<Self>(self); }

    template <typename Self>
    Self&& gap(this Self&& self, float g) { self.state->gap = g; return std::forward<Self>(self); }
    template <typename Self>
    Self&& align_x(this Self&& self, Alignment a) { self.state->align_x = a; return std::forward<Self>(self); }
    template <typename Self>
    Self&& align_y(this Self&& self, Alignment a) { self.state->align_y = a; return std::forward<Self>(self); }

    template <typename Self>
    Self&& clip(this Self&& self, bool c = true) { self.state->clip = c; return std::forward<Self>(self); }

    template <typename Self>
    Self&& on_mouse_down(this Self&& self, MouseCallback cb) { self.state->on_mouse_down = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& on_mouse_up(this Self&& self, MouseCallback cb) { self.state->on_mouse_up = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& on_mouse_move(this Self&& self, MouseMotionCallback cb) { self.state->on_mouse_move = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& on_key_down(this Self&& self, KeyCallback cb) { self.state->on_key_down = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& on_key_up(this Self&& self, KeyCallback cb) { self.state->on_key_up = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& on_text(this Self&& self, TextCallback cb) { self.state->on_text = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& on_hover(this Self&& self, HoverCallback cb) { self.state->on_hover = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& on_click(this Self&& self, ClickCallback cb) { self.state->on_click = std::move(cb); return std::forward<Self>(self); }
    template <typename Self>
    Self&& grabs_keyboard(this Self&& self, bool g = true) { self.state->grabs_keyboard = g; return std::forward<Self>(self); }

    void generate_ui(LayoutContext& ctx) const { state->generate_ui(ctx); }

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
            child->generate_ui(ctx);
        }
    }
};

} // namespace agt::ui
