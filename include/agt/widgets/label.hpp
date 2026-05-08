#pragma once

#include <agt/widgets/widgets.hpp>

namespace agt::ui {

struct LabelState : WidgetState {
    std::string text;

    ElementConfig generate_config() const override {
        ElementConfig cfg;
        apply_base_config(cfg);
        cfg.data = TextData(text);
        return cfg;
    }
};

struct Label : public WidgetHandle<Label, LabelState> {
    using WidgetHandle::WidgetHandle;
    Label(std::string text = "") : WidgetHandle(std::make_shared<LabelState>()) {
        state->text = std::move(text);
    }

    Label& text(std::string t) { state->text = std::move(t); return *this; }
    const std::string& text() const { return state->text; }
};

}
