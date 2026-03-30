#pragma once

#include <agt/ui/widgets/rect.hpp>
#include <agt/ui/widgets/label.hpp>
#include <agt/ui/widgets/button.hpp>
#include <agt/ui/widgets/hbox.hpp>

#include <variant>

namespace agt::ui {

using Widget = std::variant<
    Label,
    Rectangle,
    Button,
    HBox
>;

struct Node {
    Widget widget;
    rect layout_rect{};

    Node() = default;

    template<typename T>
    Node(T&& w) : widget(std::forward<T>(w)) {}

    size measure(constraints c, Data& d) {
        return std::visit([&](auto& w) {
            return w.measure(c, d);
        }, widget);
    }

    void layout(rect r, Data& d) {
        layout_rect = r;

        std::visit([&](auto& w) {
            w.layout(r, d);
        }, widget);
    }

    void draw(Data& d) {
        std::visit([&](auto& w) {
            w.draw(layout_rect, d);
        }, widget);
    }

    bool on_mouse_down(input::MouseButton b, Data& d) {
        return std::visit([&](auto& w) -> bool {
            if constexpr (requires { w.on_mouse_down(b, layout_rect, d); })
                return w.on_mouse_down(b, layout_rect, d);
            return false;
        }, widget);
    }

    bool on_mouse_up(input::MouseButton b, Data& d) {
        return std::visit([&](auto& w) -> bool {
            if constexpr (requires { w.on_mouse_up(b, layout_rect, d); })
                return w.on_mouse_up(b, layout_rect, d);
            return false;
        }, widget);
    }

    bool on_mouse_move(glm::uvec2 p, Data& d) {
        return std::visit([&](auto& w) -> bool {
            if constexpr (requires { w.on_mouse_move(p, layout_rect, d); })
                return w.on_mouse_move(p, layout_rect, d);
            return false;
        }, widget);
    }

    Node* find_node_at(glm::uvec2 p, Data& d) {
        if (!layout_rect.contains(p))
            return nullptr;

        return std::visit([&](auto& w) -> Node* {
            if constexpr (requires { w.find_node_at(p, layout_rect, d); })
                return w.find_node_at(p, layout_rect, d);
            return this;
        }, widget);
    }
};


} // namespace agt::ui
