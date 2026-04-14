#pragma once
#include "agt/ui/element.hpp"
#include "agt/ui/utils.hpp"

namespace agt::ui {

class LayoutContext {
    // Temporary stack to track adding elements
    // The element that is behind the top-most element is the parent
    std::vector<Element> element_stack;
    // Actual storage for element, in post-order
    std::vector<Element> post_order_element;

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
};

static void fit_element_height(std::vector<Element>& post_order_elements);
static void fit_element_width(std::vector<Element>& post_order_elements);

} // namespace agt::ui
