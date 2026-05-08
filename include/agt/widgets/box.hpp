#pragma once

#include <agt/widgets/widgets.hpp>

namespace agt::ui {

struct BoxState : WidgetState {
    LayoutDirection direction;
    std::vector<WidgetPtr> children;

    ElementConfig generate_config() const override {
        ElementConfig cfg;
        apply_base_config(cfg);
        cfg.direction = direction;
        for (const auto& child : children) {
            cfg.children.push_back(child->generate_config());
        }
        return cfg;
    }
};

template <typename Derived>
class BoxBase : public WidgetHandle<Derived, BoxState> {
public:
    using WidgetHandle<Derived, BoxState>::WidgetHandle;
    using WidgetHandle<Derived, BoxState>::state;

    Derived& add(WidgetPtr child) {
        state->children.push_back(std::move(child));
        return static_cast<Derived&>(*this);
    }
};

class Box : public BoxBase<Box> {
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

class HBox : public BoxBase<HBox> {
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

class VBox : public BoxBase<VBox> {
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
