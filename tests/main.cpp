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
    Label frametime;
    Label interaction;
    Label input_field;
    Root root;

    Application() {
        uint32_t def_size = 14;
        uint32_t title_size = 28;
        uint32_t header_size = 20;

        frametime = Label("Frametime: 0ms")
            .font_size(def_size)
            .padding(8)
            .background(0.2, 0.2, 0.2)
            .align_x(Alignment::CENTER);

        interaction = Label("Interaction: None")
            .font_size(def_size)
            .padding(4)
            .background(0.1, 0.3, 0.1)
            .grow_x();

        input_field = Label("Type here...")
            .font_size(def_size)
            .grow_x().fit_y()
            .background(0.05, 0.05, 0.05)
            .padding(8)
            .grabs_keyboard(true)
            .on_text([this](const std::string& t) {
                if (input_field.text() == "Type here...")
                    input_field.text("");
                input_field.text(input_field.text() + t);
            })
            .on_key_down([this](input::KeyEvent k) {
                if (k.keycode == KEY_BACKSPACE) {
                    auto s = input_field.text();
                    if (!s.empty()) {
                        s.pop_back();
                        input_field.text(s);
                    }
                }
                interaction.text(std::format("Interaction: key_down ({})", k.keycode));
            });

        root = Root {
            VBox {
                HBox {
                    Label("agt feature test")
                        .font_size(title_size)
                        .grow_x().padding(15, 10)
                        .background(0.2, 0.3, 0.4),
                    frametime.grow_x()
                }.grow_x().gap(1),

                HBox {
                    VBox {
                        Label("Layout & Sizing").font_size(header_size).padding(4),

                        VBox {
                            Label("50% Width").width_percent(0.5).background(0.5, 0.2, 0.2).padding(4).font_size(def_size),
                            Label("80% Width").width_percent(0.8).background(0.2, 0.5, 0.2).padding(4).font_size(def_size),
                        }.grow_x().gap(4).padding(8).background(0.1, 0.1, 0.1),

                        VBox {
                            Label("Alignment Test").font_size(def_size),
                            HBox {
                                Label("Top").align_y(Alignment::BEGIN).background(0.3, 0.3, 0.3).padding(8),
                                Label("Center").align_y(Alignment::CENTER).background(0.4, 0.4, 0.4).padding(8),
                                Label("Bottom").align_y(Alignment::END).background(0.5, 0.5, 0.5).padding(8),
                            }.grow_x().height(80).gap(8).background(0.15, 0.15, 0.15).padding(4)
                        }.grow_x().gap(4).padding(8).background(0.1, 0.1, 0.1),

                        HBox {
                            Label("Grow").grow_x().background(0.2, 0.2, 0.5).padding(8),
                            Label("Fixed 100").width(100).background(0.5, 0.2, 0.5).padding(8),
                            Label("Fit").fit_x().background(0.2, 0.5, 0.5).padding(8),
                        }.grow_x().gap(10).padding(8).background(0.1, 0.1, 0.1)
                    }.grow_x().gap(10).padding(10).background(0.12, 0.12, 0.12),

                    VBox {
                        Label("Interactions").font_size(header_size).padding(4),

                        HBox {
                            Label("Hover & Click")
                                .grow_x().padding(12)
                                .background(0.3, 0.3, 0.3)
                                .font_size(def_size)
                                .on_hover([this](bool hovered) {
                                    interaction.text(std::format("Interaction: hover ({})", hovered ? "Enter" : "Leave"));
                                })
                                .on_click([this](input::MouseButton b) {
                                    interaction.text(std::format("Interaction: click (button {})", (int)b));
                                }),

                            Label("Mouse Move")
                                .grow_x().padding(12)
                                .background(0.3, 0.3, 0.3)
                                .font_size(def_size)
                                .on_mouse_move([this](input::MouseMotion m) {
                                    interaction.text(std::format("Interaction: mouse_move ({}, {})", m.pos.x, m.pos.y));
                                })
                        }.grow_x().gap(8),

                        VBox {
                            Label("Bubbling Test (Click Child)").font_size(def_size).align_x(Alignment::CENTER),
                            Label("Child (No Listener)")
                                .padding(10)
                                .background(0.4, 0.2, 0.4)
                                .grow_x()
                        }
                        .padding(8)
                        .background(0.2, 0.2, 0.2)
                        .on_mouse_down([this](input::MouseButton b) {
                            interaction.text("Interaction: bubbled mouse_down");
                        }),

                        VBox {
                            Label("Keyboard Input").font_size(def_size),
                            input_field
                        }.grow_x().gap(4),

                        VBox {
                            Label("Clipping Test").font_size(header_size).padding(4),
                            VBox {
                                Label("Clipped Content")
                                    .width(200).height(200)
                                    .background(0.8, 0.2, 0.2)
                                    .padding(40)
                                    .font_size(def_size)
                            }
                            .width(100).height(100)
                            .background(0.2, 0.2, 0.2)
                            .clip(true)
                        }.grow_x().gap(4)

                    }.grow_x().gap(10).padding(10).background(0.12, 0.12, 0.12)
                }.grow_x().grow_y().gap(1),

                interaction
            }
            .grow_x().grow_y()
            .background(0.08, 0.08, 0.08)
        };
    }

    void update(uint32_t dt) {
        frametime.text(std::format("Frametime: {}ms", dt));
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

    agt::gl::Renderer gl_renderer(*backend, el);
    FontManager fonts;

    Application application;

    WindowPtr window = backend->create_window(1080, 720, "foo");

    window->close.subscribe([&](auto unsub) { el.stop(); });

    UIRoot ui_root([&application](LayoutContext& ctx) { application.generate_ui(ctx); },
                   [&application](uint32_t dt) { application.update(dt); },
                   {0.1, 0.1, 0.1},
                   {window->state.width, window->state.height},
                   fonts,
                   gl_renderer);
    agt::gl::Window gl_window(gl_renderer, window.get(), ui_root);

    window->show();

    el.start();
}
