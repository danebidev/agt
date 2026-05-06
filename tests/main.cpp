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
    uint32_t frame_time;
    float width = 200;
    int direction = 1;
    AttachPoint attach_point = AttachPoint::TOP_LEFT;

    void update(uint32_t dt) {
        frame_time = dt;

        width += dt / 1000. * 150. * direction;
        if (width > 300) {
            direction = -1;
            attach_point = static_cast<AttachPoint>((static_cast<int>(attach_point) + 1) % 9);
        }
        else if (width < 100) {
            direction = 1;
            attach_point = static_cast<AttachPoint>((static_cast<int>(attach_point) + 1) % 9);
        }
    }

    void get_element_tree(LayoutContext& layout_ctx) {
        layout_ctx.add_element(
            ElementConfig {
                .position = ElementPosition::absolute(1, {0, 0}),
                .width = ElementSize::fixed(500),
                .height = ElementSize::fit(),
                .data = TextData(std::format("Frametime: {}ms", frame_time)),
            }
        );

        layout_ctx.add_element(
            ElementConfig {
            .width = ElementSize::grow(),
            .height = ElementSize::grow(),
            .direction = LayoutDirection::COLUMN, 
            .align_x = Alignment::CENTER,
            .align_y = Alignment::CENTER,
            .padding = Padding {200, 200, 200, 200},
            .children = {
                ElementConfig {
                .width = ElementSize::fixed(width),
                .height = ElementSize::fixed(200),
                .background = {0, 255, 0},
                .children = {
                    ElementConfig {
                        .position = ElementPosition::attach_parent(
                            1, static_cast<AttachPoint>((static_cast<int>(attach_point) * (direction + 3)) % 9), attach_point
                        ),
                        .width = ElementSize::fixed(100),
                        .height = ElementSize::fixed(100),
                        .background = {255, 0, 0},
                        .on_mouse_down = [](input::MouseButton b) {
                            dwhbll::console::info("enjoy main");
                        }
                    }
                },
                },
                ElementConfig {
                    .width = ElementSize::fixed(300),
                    .height = ElementSize::fixed(200),
                    .background = {0, 0, 255}
                }
            },
            }
	      );
    }
};

int main(int argc, char** argv) {
    signal(SIGABRT, s);
    signal(SIGSEGV, s);
    signal(SIGFPE, s);
    dwhbll::console::setLevel(dwhbll::console::Level::TRACE);
    dwhbll::console::setWantColors(true);

    utils::EventLoop el;
    backend::Backend* backend;
    if(argc >= 2 && strcmp(argv[1], "--wayland") == 0)
        backend = new wl::Backend(el);
    else
        backend = new x11::Backend(el);

    WindowPtr window = backend->create_window(1080, 720, "foo");

    window->close.subscribe([&](auto unsub) { el.stop(); });

    agt::gl::Renderer gl_renderer(*backend, el);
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
