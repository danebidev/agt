#pragma once

#include <agt/ui/ui.hpp>

#include <string>

namespace agt::ui {

struct Label {
    std::string text;

    Label(std::string s = "")
        : text(s) {}

    size measure(constraints, Data&);
    void layout(rect, Data&) {};
    void draw(rect, Data&);
};

}
