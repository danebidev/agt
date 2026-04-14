#pragma once
#include "agt/ui/draw.hpp"

namespace agt::ui {

struct Data {
    draw::DrawCtx& draw_ctx;
    struct TextRendering& text_render;
};

} // namespace agt::ui
