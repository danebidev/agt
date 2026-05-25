#pragma once

#include <agt/widgets/widgets.hpp>

namespace agt::ui {

struct LabelState : WidgetState {
    std::string text;
    TextConfig config;

    void generate_ui(LayoutContext& ctx) const override {
        ElementConfig cfg = get_base_config();
        cfg.data = TextData(text, config);
        ctx.open_element(cfg);
        ctx.close_element();
    }
};

struct Label : public WidgetHandle<LabelState> {
    using WidgetHandle::WidgetHandle;
    Label(std::string text = "") : WidgetHandle(std::make_shared<LabelState>()) {
        state->text = std::move(text);
    }

    template <typename Self>
    Self&& text(this Self&& self, std::string t) { self.state->text = std::move(t); return std::forward<Self>(self); }
    const std::string& text() const { return state->text; }

    template <typename Self>
    Self&& font_size(this Self&& self, uint32_t s) { self.state->config.font_size = s; return std::forward<Self>(self); }
    uint32_t font_size() const { return state->config.font_size; }
};

}
