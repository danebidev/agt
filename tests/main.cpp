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
            ElementConfig {
                .width = ElementSize::fixed(item_width),
                .height = ElementSize::grow(),
                .direction = LayoutDirection::ROW,
                .padding = {5, 5, 5, 5},
                .gap = 15,
                .background = {0.067, 0.067, 0.106},
                .children = {
                    ElementConfig {
                        .width = ElementSize::grow(),
                        .height = ElementSize::fixed(0),
                        .padding = {0, 10, 0, 10},
                        .data = TextData(
                            "dwhbll will have a python module that is built against libelogind as a replacement for libsystemd to compile but your distro may not have systemd in the containers, i don't think it's a toplevel my wm thinks it's a version mismatch",
                            TextConfig {
                                .alignment = TextAlign::LEFT,
                            }
                        )
                    },
                    ElementConfig {
                        .width = ElementSize::grow(),
                        .height = ElementSize::fixed(0),
                        .padding = {0, 10, 0, 10},
                        .data = TextData(
                            "dwhbll will now build with c++26 tho, with a lot of stuff that you don't have to worry about your tablet moving 0.1cm to the right then you can go chat with them just to force them to run in wayland by default it's bios pass that is required even for booting usb and fix it :xdd:",
                            TextConfig {
                                .alignment = TextAlign::CENTER,
                            }
                        )
                    },
                    ElementConfig {
                        .width = ElementSize::grow(),
                        .height = ElementSize::fixed(0),
                        .padding = {0, 10, 0, 10},
                        .data = TextData(
                            "he messaged me like 7 months ago, i read it and forgot to change it for mobile data? i feel like it's just cutting the gameplay short for great british :xdd:",
                            TextConfig {
                                .alignment = TextAlign::RIGHT,
                            }
                        )
                    }
                }
            }
        );
    }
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
