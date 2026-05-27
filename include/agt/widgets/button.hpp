#pragma once

#include <agt/widgets/widgets.hpp>

namespace agt::ui {

struct ButtonState : WidgetState {
    std::string text;
    TextConfig config;
    bool hovered = false;
    bool pressed = false;

    void generate_ui(LayoutContext& ctx) const override {
        ElementConfig cfg = get_base_config();
        
        Color base_color = cfg.background.value_or(Color(0.25f, 0.25f, 0.25f));
        if (pressed) {
            cfg.background = base_color * 0.7f;
        } else if (hovered) {
            cfg.background = base_color * 1.2f;
        } else {
            cfg.background = base_color;
        }
        
        ctx.open_element(cfg);

        ElementConfig label_cfg;
        label_cfg.data = TextData(text, config);
        label_cfg.align_x = Alignment::CENTER;
        label_cfg.align_y = Alignment::CENTER;
        label_cfg.width = ElementSize::grow();
        label_cfg.height = ElementSize::grow();
        
        ctx.open_element(label_cfg);
        ctx.close_element();

        ctx.close_element();
    }
};

struct Button : public WidgetHandle<ButtonState> {
    using WidgetHandle::WidgetHandle;
    Button(std::string text = "") : WidgetHandle(std::make_shared<ButtonState>()) {
        state->text = std::move(text);
        state->padding = {8, 16, 8, 16};
        
        auto s = state;
        on_hover([s](bool h) { s->hovered = h; });
        on_mouse_down([s](input::MouseButton) { s->pressed = true; });
        on_mouse_up([s](input::MouseButton) { s->pressed = false; });
    }

    template <typename Self>
    Self&& text(this Self&& self, std::string t) { self.state->text = std::move(t); return std::forward<Self>(self); }
    const std::string& text() const { return state->text; }

    template <typename Self>
    Self&& font_size(this Self&& self, uint32_t s) { self.state->config.font_size = s; return std::forward<Self>(self); }
    uint32_t font_size() const { return state->config.font_size; }
};

}
