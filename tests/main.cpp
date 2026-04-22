#include "agt/ui/element.hpp"
#include "agt/ui/layout_context.hpp"
#include <agt/backend/wl.hpp>
// #include <agt/backend/wl-input.hpp>
#include <agt/backend/x11.hpp>
#include <agt/gl/gl.hpp>
#include <agt/gl/shaders.hpp>
#include <agt/ui/text.hpp>
#include <agt/ui/ui.hpp>

#include <csignal>
#include <dwhbll/console/Logging.h>
#include <dwhbll/console/debug.hpp>

using namespace agt;
using namespace agt::wl;
using namespace agt::ui;
using namespace agt::draw;
using namespace agt::backend;

void s(int sig) { dwhbll::debug::panic("Signal received: {}", sig); }

struct Application {
    uint32_t item_width = 700;
    int8_t direction = 1;

    void update(uint32_t dt) {
        item_width += 5 * direction * (dt / 70.);

        if (item_width > 900) {
            direction = -1;
        }
        else if (item_width < 600) {
            direction = 1;
        }
    }

    void get_element_tree(LayoutContext& layout_ctx) {
        layout_ctx.add_element(
	            ElementConfig{.width = ElementSize::fixed(500),
	                          .height = ElementSize::fixed(500),
	                          .direction = LayoutDirection::COLUMN,
	                          .align_x = Alignment::END,
	                          .align_y = Alignment::END,
	                          .padding = {20, 10, 20, 10},
	                          .gap = 5,
	                          .background = {255, 0, 0},
	                          .children = {
	                            ElementConfig{
	                                .width = ElementSize::fixed(100),
	                                .height = ElementSize::fixed(50),
	                                .background = {0, 255, 0}},
	                            ElementConfig{
	                                .width = ElementSize::fixed(200),
	                                .height = ElementSize::fixed(100),
	                                .background = {0, 0, 255}}}});    }
};

int main() {
    signal(SIGABRT, s);
    signal(SIGSEGV, s);
    signal(SIGFPE, s);
    dwhbll::console::setLevel(dwhbll::console::Level::TRACE);
    dwhbll::console::setWantColors(true);

    utils::EventLoop el;
    x11::Backend backend(el);

    WindowPtr window = backend.create_window(1080, 720, "foo");

    window->close.subscribe([&](auto unsub) { el.stop(); });

    agt::gl::Renderer gl_renderer(backend, el);
    TextRendering text;

    Application application;

    UIRoot ui_root([&application](LayoutContext& ctx) { application.get_element_tree(ctx); },
                   [&application](uint32_t dt) {application.update(dt); },
                   {0.1, 0.4, 0.9},
                   {window->state.width, window->state.height},
                   text);
    agt::gl::Window gl_window(gl_renderer, window.get(), ui_root);

    el.start();
}
