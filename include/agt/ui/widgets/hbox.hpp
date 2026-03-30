#pragma once

#include <agt/ui/ui.hpp>

#include <glm/ext/vector_uint2.hpp>

namespace agt::ui {

struct HBox {
    std::vector<Node> children;
    uint32_t spacing = 0;

    HBox() = default;

    template<typename... Ts>
    HBox(Ts&&... args) {
        (children.emplace_back(std::forward<Ts>(args)), ...);
    }

    size measure(constraints, Data&);
    void layout(rect, Data&);
    void draw(rect, Data&);

    Node* find_node_at(glm::uvec2, rect, Data&);
    bool on_mouse_move(glm::uvec2, rect, Data&);
};

}
