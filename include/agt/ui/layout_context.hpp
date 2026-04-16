#pragma once
#include "agt/ui/element.hpp"
#include "agt/ui/utils.hpp"

namespace agt::ui {

class LayoutContext {
    // Temporary stack to track adding elements
    // The element that is behind the top-most element is the parent
    std::vector<Element> stack;
    // Actual storage for element, in post-order
    std::vector<Element> element_list;

    uint32_t max_id;

  public:
    // Root element properties
    uint32_t width, height;
    Color background;

    LayoutContext(Color background, Size size) :
        background(background), width(size.width), height(size.height) {}
    void begin_layout();
    void end_layout();
    void draw(Data& data);
    void add_element(ElementConfig config);

  private:
    void open_element(ElementConfig config);
    void close_element();

    void fit_height();
    void fit_width();
    void grow_height();
    void grow_width();
};

static uint32_t clamp(uint32_t value, Clamp clamp);

} // namespace agt::ui
