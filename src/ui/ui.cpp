#include <agt/ui/element.hpp>
#include <agt/ui/ui.hpp>

#include <dwhbll/console/Logging.h>

namespace agt::ui {

void UIRoot::update(uint32_t dt) {
    callback(dt);
}

void UIRoot::compute_layout() {
    layout_ctx.begin_layout();
    generator(layout_ctx);
    layout_ctx.end_layout(data.text_render);
}

draw::DrawCtx& UIRoot::draw() {
    draw_ctx.cmds.clear();
    draw_ctx.indices.clear();
    draw_ctx.vertices.clear();

    layout_ctx.draw(data);
    return draw_ctx;
}

void UIRoot::set_size(uint32_t width, uint32_t height) {
    layout_ctx.width = width;
    layout_ctx.height = height;
    draw_ctx.update_size({width, height});
}

void UIRoot::bind_input(input::Input& input) {
    input.mouse_down.subscribe([this](input::MouseButton b) {
        // if (auto found = node.find_node_at(last_mouse_pos, data)) {
        //     if (found->on_mouse_down(b, data)) {
        //         pressed_node = found;
        //     }
        // }
    });

    input.mouse_up.subscribe([this](input::MouseButton b) {
        // if (pressed_node) {
        //     pressed_node->on_mouse_up(b, data);
        //     pressed_node = nullptr;
        // }
    });

    input.mouse_move.subscribe([this](input::MouseMotion m) {
        // last_mouse_pos = m.pos;
        // node.on_mouse_move(last_mouse_pos, data);
    });
}

} // namespace agt::ui
