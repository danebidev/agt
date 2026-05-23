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
            .position(ElementPosition::absolute(1, {10, 10}))
            .width(200).height(ElementSize::fit())
            .background(0.2, 0.2, 0.2)
            .padding(5);

        moving_label = Label("floating")
            .fit_x().fit_y()
            .background(1, 0.5, 0)
            .padding(5);

        moving_box = HBox {
            Label("L").background(0.8, 0.2, 0.2).padding(10),
            VBox {
                Label("Top").background(0.2, 0.8, 0.2).padding(5).grow_x(),
                Label("Bottom").background(0.2, 0.2, 0.8).padding(5).grow_x(),
            }.grow_x().gap(5),
            Label("R").background(0.8, 0.2, 0.8).padding(10),
        }
        .width(width).height(150)
        .background(0.1, 0.1, 0.1)
        .gap(10)
        .padding(10)
        .align_x(Alignment::CENTER)
        .align_y(Alignment::CENTER);

        root = Root {
            frametime_label,
            VBox {
                Label("agt test")
                    .width(ElementSize::fit())
                    .height(40)
                    .background(0.3, 0.3, 0.3)
                    .padding(10, 5)
                    .align_x(Alignment::CENTER),

                moving_box,

                HBox {
                    Label("Left").background(0.4, 0.2, 0.2).padding(10).grow_x(),
                    Label("Right").background(0.2, 0.4, 0.2).padding(10).grow_x(),
                }.grow_x().gap(20),

                Label("footer")
                    .grow_x().height(ElementSize::fit())
                    .background(0, 0, 0)
                    .padding(5)
            }
            .grow_x().grow_y()
            .align_x(Alignment::CENTER)
            .align_y(Alignment::CENTER)
            .padding(50)
            .background(0.15, 0.15, 0.15)
            .gap(20)
        };
    }

    void update(uint32_t dt) {
        frametime_label.text(std::format("Frametime: {}ms", dt));

        width += dt / 1000. * 100. * direction;
        if (width > 500) {
            direction = -1;
            attach_point = static_cast<AttachPoint>((static_cast<int>(attach_point) + 1) % 9);
        }
        else if (width < 200) {
            direction = 1;
            attach_point = static_cast<AttachPoint>((static_cast<int>(attach_point) + 1) % 9);
        }

        moving_label.position(ElementPosition::attach_parent(
            2, AttachPoint::CENTER, attach_point
        ));

        moving_box.width(width);
    }

    void generate_ui(LayoutContext& ctx) {
        root.generate(ctx);
        ctx.add_element(moving_label.generate_config());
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
