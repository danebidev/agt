#pragma once

#include <agt/widgets/widgets.hpp>

namespace agt::ui {

struct BoxState : WidgetState {
    LayoutDirection direction;
    std::vector<WidgetPtr> children;

    void generate_ui(LayoutContext& ctx) const override {
        ElementConfig cfg = get_base_config();
        cfg.direction = direction;
        ctx.open_element(cfg);
        for (const auto& child : children) {
            child->generate_ui(ctx);
        }
        ctx.close_element();
    }
};

class BoxBase : public WidgetHandle<BoxState> {
public:
    using WidgetHandle<BoxState>::WidgetHandle;
    using WidgetHandle<BoxState>::state;

    template <typename Self>
    Self&& add(this Self&& self, WidgetPtr child) {
        self.state->children.push_back(std::move(child));
        return std::forward<Self>(self);
    }
};

class Box : public BoxBase {
public:
    using BoxBase::BoxBase;
    Box(LayoutDirection dir)
        : BoxBase(std::make_shared<BoxState>()) {
        state->direction = dir;
    }

    Box(LayoutDirection dir, std::initializer_list<WidgetPtr> children)
        : Box(dir) {
        for (auto& child : children) {
            state->children.push_back(child);
        }
    }
};

class HBox : public BoxBase {
public:
    using BoxBase::BoxBase;
    HBox() : BoxBase(std::make_shared<BoxState>()) {
        state->direction = LayoutDirection::ROW;
    }
    HBox(std::initializer_list<WidgetPtr> children) : HBox() {
        for (auto& child : children) {
            state->children.push_back(child);
        }
    }
};

class VBox : public BoxBase {
public:
    using BoxBase::BoxBase;
    VBox() : BoxBase(std::make_shared<BoxState>()) {
        state->direction = LayoutDirection::COLUMN;
    }
    VBox(std::initializer_list<WidgetPtr> children) : VBox() {
        for (auto& child : children) {
            state->children.push_back(child);
        }
    }
};

}
