#include <agt/gl/gl.hpp>

#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>
#include <glbinding/gl43/gl.h>

using namespace agt::draw;
using namespace dwhbll::console;
using namespace gl;

namespace agt::gl {

void update_texture(Texture& tex) {
    ASSERT(tex.status != Texture::Status::OK);
    TRACE_FUNC();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    switch(tex.status) {
        case Texture::Status::CREATE: {
            GLuint id = 0;
            glGenTextures(1, &id);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, id);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tex.sz.width, tex.sz.height, 
                         0, GL_RGBA, GL_UNSIGNED_BYTE, tex.buf.data());

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            tex.status = Texture::Status::OK;
            tex.id = id;
            break;
        }
        case Texture::Status::UPDATE: {
            // TODO
            break;
        }
        case Texture::Status::DELETE: {
            glDeleteTextures(1, &tex.id);
            break;
        }
        case Texture::Status::OK:
            dwhbll::debug::unreachable();
    }
}

void Window::frame(uint32_t diff) {
    if(!init_done) {
        if(!backend_window->is_ready())
            return;

        TRACE_FUNC("window gl init");
        egl_surface = eglCreateWindowSurface(renderer.display(), renderer.config(), 
                                             (EGLNativeWindowType) backend_window->native_surface(),
                                             NULL);
        make_current();
        renderer.shader->use();
        eglSwapInterval(renderer.display(), 0);

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(draw::Vertex), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(draw::Vertex),
                              (void*) sizeof(glm::vec3));
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(draw::Vertex),
                              (void*) (2*sizeof(glm::vec3)));
        glEnableVertexAttribArray(2);

        glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(draw::Vertex),
                              (void*) (2*sizeof(glm::vec3) + sizeof(glm::vec2)));
        glEnableVertexAttribArray(3);

        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

        glBindVertexArray(0);
        init_done = true;
    }

    make_current();

    ui_root.set_size(backend_window->state.width, backend_window->state.height);
    glViewport(0, 0, backend_window->state.width, backend_window->state.height);
    glBindVertexArray(vao);

    ui_root.update(diff);
    ui_root.compute_layout();
    const DrawCtx& draw_ctx = ui_root.draw();
    // if(!draw_ctx.ctx_changed)
    //     return;
    // TRACE_FUNC("drawing ui frame");

    // TODO: use glBufferSubData when possible
    glBufferData(GL_ARRAY_BUFFER, draw_ctx.vertices.size() * sizeof(Vertex),
                 draw_ctx.vertices.data(), GL_DYNAMIC_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, draw_ctx.indices.size() * sizeof(uint16_t),
                 draw_ctx.indices.data(), GL_DYNAMIC_DRAW);

    for(auto& tex : draw_ctx.textures) {
        if(tex.status != Texture::Status::OK)
            update_texture(tex);
    }

    renderer.shader->use();
    // TODO: only update if it changed
    renderer.shader->setmat4("proj", draw_ctx.proj);

    glClearColor(draw_ctx.clear_color.r, draw_ctx.clear_color.g,
                 draw_ctx.clear_color.b, 1.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    for(auto cmd : draw_ctx.cmds) {
        switch(cmd.type) {
        case CmdType::TRIANGLE:
            // TRACE_FUNC("drawing triangle");
            if(cmd.texture != -1) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, draw_ctx.textures[cmd.texture].id);
            }
            glDrawElements(GL_TRIANGLES, cmd.count, GL_UNSIGNED_SHORT,
                           (void*) (cmd.first_index * sizeof(uint16_t)));
            break;
        case CmdType::LINE:
            // TRACE_FUNC("drawing lines");
            glDrawElements(GL_LINES, cmd.count, GL_UNSIGNED_SHORT,
                           (void*) (cmd.first_index * sizeof(uint16_t)));
            break;
        }
    }

    draw_ctx.finish_frame();
    eglSwapBuffers(renderer.display(), egl_surface);
}

Window::Window(Renderer& rendering_, backend::Window* window_, ui::UIRoot& ui_root_) 
    : renderer(rendering_),
      backend_window(window_),
      ui_root(ui_root_) {
    backend_window->frame.subscribe([&](auto unsub, uint32_t diff) {
        // TRACE_FUNC("window frame");
        frame(diff);
    });

    backend_window->resize.subscribe([&](auto unsub, uint32_t w, uint32_t h) {
        ui_root.set_size(w, h);
        backend_window->frame(0);
    });

    backend_window->input.mouse_down.subscribe([this](input::MouseButton b) {
        ui_root.on_mouse_down(b);
    });

    backend_window->input.mouse_up.subscribe([this](input::MouseButton b) {
        ui_root.on_mouse_up(b);
    });

    backend_window->input.mouse_move.subscribe([this](input::MouseMotion m) {
        ui_root.on_mouse_move(m);
    });

    backend_window->input.key_down.subscribe([this](input::KeyEvent k) {
        ui_root.on_key_down(k);
    });

    backend_window->input.key_up.subscribe([this](input::KeyEvent k) {
        ui_root.on_key_up(k);
    });

    backend_window->input.text.subscribe([this](const std::string& t) {
        ui_root.on_text(t);
    });

    // TODO: this is an hack
    if(backend_window->is_ready())
        frame(0);
}

Window::~Window() {
    ::gl::glDeleteBuffers(1, &ebo);
    ::gl::glDeleteBuffers(1, &vbo);
    ::gl::glDeleteVertexArrays(1, &vao);

    renderer.make_current(EGL_NO_SURFACE);
    if(egl_surface)
        eglDestroySurface(renderer.display(), egl_surface);
}

void Window::make_current() {
    renderer.make_current(egl_surface);
}

} // namespace agt::gl
