#pragma once
#include "agt/ui/element.hpp"
#include "agt/ui/utils.hpp"

#include <stack>

namespace agt::ui {

class LayoutContext {
    // Temporary stack tracking elements
    // The element that is behind the top-most element is the parent
    std::stack<Element> stack;
    // Temporary stack tracking childrens
    std::vector<Element> children_stack;
    // Final backing storage for all elements
    std::vector<Element> element_list;
    std::vector<Element> last_element_list;

    // Mapping from id -> element_list index
    std::vector<size_t> id_map;

    // Element tree roots.
    // We have one main root; floating elements also come with their own roots
    std::vector<size_t> root_indices;

    // temporary queue for various operations.
    // probably operate cleaner if we use a reusable pool allocator
    // and construct a new vector on that allocator every time instead
    std::vector<size_t> queue;

    std::stack<size_t> children_start_stack;

    size_t max_id;

  public:
    // Screen properties
    uint32_t width, height;
    Color background;

    LayoutContext(const Color background, const Size size) :
        background(background), width(size.width), height(size.height) {}

    enum class Axis { HORIZONTAL, VERTICAL };

    void begin_layout();
    bool end_layout(FontManager& fonts);

    void draw(Data& data);

    Element* find_element_at(float x, float y);
    Element* get_element(size_t index);
    Element* get_element_by_id(size_t id);

    void open_element(const ElementConfig config);
    void close_element();

    template <typename F>
    void element(const ElementConfig& config, F&& children) {
        open_element(config);
        children();
        close_element();
    }

    void element(const ElementConfig& config) {
        open_element(config);
        close_element();
    }

  private:
    void measure_text(FontManager& fonts);
    void fit_axis(Axis axis);
    void grow_axis(Axis axis);

    void fit_height() { fit_axis(Axis::VERTICAL); }
    void fit_width() { fit_axis(Axis::HORIZONTAL); }
    void grow_height() { grow_axis(Axis::VERTICAL); }
    void grow_width() { grow_axis(Axis::HORIZONTAL); }


    void wrap_text(FontManager& fonts);
    void position();

    void draw_element(Data& data, const Element& element);

    // Add the children idx to the queue
    void extend_queue(const ElementSlice& slice);
};

} // namespace agt::ui
