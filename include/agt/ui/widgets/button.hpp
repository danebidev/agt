#pragma once

#include <agt/ui/ui.hpp>
#include <agt/ui/widgets/label.hpp>

#include <memory>

namespace agt::ui {

struct Node;

struct Button {
private:
    std::unique_ptr<Node> label_node;
    bool pressed = false;
    bool hovered = false;

public:
    uint32_t padding;
    
    Button(std::string s = "Click me!", uint32_t padding_ = 15);

    Button(Button&&) noexcept = default;
    Button& operator=(Button&&) noexcept = default;

    Button(const Button&) = delete;
    Button& operator=(const Button&) = delete;

    size measure(constraints, Data&);
    void layout(rect, Data&);
    void draw(rect, Data&);

    bool on_mouse_down(input::MouseButton, rect, Data&);
    bool on_mouse_up(input::MouseButton, rect, Data&);
    bool on_mouse_move(glm::vec2, rect, Data&);

    void set_text(std::string s);
};

}
