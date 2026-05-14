#include <agt/ui/element.hpp>
#include <agt/ui/layout_context.hpp>
#include <agt/backend/wl.hpp>
#include <agt/backend/x11.hpp>
#include <agt/gl/gl.hpp>
#include <agt/gl/shaders.hpp>
#include <agt/ui/text.hpp>
#include <agt/ui/ui.hpp>

#include <agt/widgets/widgets.hpp>
#include <agt/widgets/label.hpp>
#include <agt/widgets/box.hpp>

#include <csignal>
#include <dwhbll/console/Logging.h>
#include <dwhbll/console/debug.hpp>

using namespace agt;
using namespace agt::ui;
using namespace agt::draw;
using namespace agt::backend;

void s(int sig) { dwhbll::debug::panic("Signal received: {}", sig); }

struct Application {
    float width = 200;
    int direction = 1;
    AttachPoint attach_point = AttachPoint::TOP_LEFT;

    Label frametime_label;
    Label moving_label;
    HBox moving_box;
    Root root;

    Application() {
        frametime_label = Label("Frametime: 0ms")
            .position(ElementPosition::absolute(1, {0, 0}))
            .width(500);

        moving_label = Label("enjoy main")
            .width(100).height(100)
            .background(1, 0, 0);

        moving_box = HBox {
            moving_label
        }
        .width(width).height(200)
        .background(0, 1, 0)
        .align_x(Alignment::CENTER)
        .align_y(Alignment::CENTER)
        .on_mouse_down([](input::MouseButton b) {
            dwhbll::console::info("hbox");
        });

        root = Root {
            frametime_label,
            VBox {
                moving_box,
                Label("Status Bar")
                    .width(300).height(50)
                    .background(0, 0, 1)
                    .padding(10)
                    .on_mouse_down([](input::MouseButton b) {
                        dwhbll::console::info("status bar");
                    })
            }
            .grow_x().grow_y()
            .align_x(Alignment::CENTER)
            .align_y(Alignment::CENTER)
            .padding(200)
            .on_mouse_down([](input::MouseButton b) {
                dwhbll::console::info("vbox");
            })
            .background(0.5, .5, .5)
        };
    }

    void update(uint32_t dt) {
        frametime_label.text(std::format("Frametime: {}ms", dt));

        width += dt / 1000. * 150. * direction;
        if (width > 300) {
            direction = -1;
            attach_point = static_cast<AttachPoint>((static_cast<int>(attach_point) + 1) % 9);
        }
        else if (width < 100) {
            direction = 1;
            attach_point = static_cast<AttachPoint>((static_cast<int>(attach_point) + 1) % 9);
        }

        moving_label.position(ElementPosition::attach_parent(
            1, static_cast<AttachPoint>((static_cast<int>(attach_point) * (direction + 3)) % 9), attach_point
        ));

        moving_box.width(width);
    }

    void generate_ui(LayoutContext& ctx) {
        root.generate(ctx);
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

    UIRoot ui_root([&application](LayoutContext& ctx) { application.generate_ui(ctx); },
                   [&application](uint32_t dt) { application.update(dt); },
                   {0.1, 0.4, 0.9},
                   {window->state.width, window->state.height},
                   text);
    agt::gl::Window gl_window(gl_renderer, window.get(), ui_root);

    el.start();
}
