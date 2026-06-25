#include <agt/gl/gl.hpp>

#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>
#include <glbinding/gl/gl.h>
#include <cstring>
#include <cmath>

using namespace agt::draw;
using namespace dwhbll::console;
using namespace gl;

namespace agt::gl {

void Window::init_buffers(size_t v_size, size_t i_size) {
    if (vbo != 0)
        glDeleteBuffers(1, &vbo);
    if (ebo != 0)
        glDeleteBuffers(1, &ebo);

    vbo_size = v_size;
    ebo_size = i_size;

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferStorage(GL_ARRAY_BUFFER, vbo_size, nullptr, GL_MAP_WRITE_BIT
                                | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT);
    mapped_vertices = (Vertex*)glMapBufferRange(GL_ARRAY_BUFFER, 0, vbo_size,
                                                 GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT
                                                    | GL_MAP_COHERENT_BIT);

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
    glBufferStorage(GL_ELEMENT_ARRAY_BUFFER, ebo_size, nullptr,
                    GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT);
    mapped_indices = (uint16_t*)glMapBufferRange(GL_ELEMENT_ARRAY_BUFFER, 0, ebo_size,
                                                   GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT
                                                    | GL_MAP_COHERENT_BIT);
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

        init_buffers(1024 * 1024, 256 * 1024);

        glBindVertexArray(0);
        init_done = true;
    }

    make_current();

    ui_root.set_size(backend_window->state.width, backend_window->state.height);
    uint32_t buf_w = std::round(backend_window->state.width * backend_window->scale);
    uint32_t buf_h = std::round(backend_window->state.height * backend_window->scale);
    renderer.set_viewport({ 0, 0, (int)buf_w, (int)buf_h });
    glBindVertexArray(vao);

    ui_root.update(diff);
    ui_root.compute_layout();

    const DrawCtx& draw_ctx = ui_root.draw();

    bool resized = false;
    size_t new_vbo_size = vbo_size;
    size_t new_ebo_size = ebo_size;

    while (draw_ctx.vertices.size() * sizeof(Vertex) > new_vbo_size) {
        new_vbo_size *= 2;
        resized = true;
    }

    while (draw_ctx.indices.size() * sizeof(uint16_t) > new_ebo_size) {
        new_ebo_size *= 2;
        resized = true;
    }

    if (resized) {
        trace("Resizing GL buffers: VBO {} -> {}, EBO {} -> {}", vbo_size, new_vbo_size, ebo_size, new_ebo_size);
        init_buffers(new_vbo_size, new_ebo_size);
    }

    // TODO: Ideally we'd update only the sections that we need
    std::memcpy(mapped_vertices, draw_ctx.vertices.data(), draw_ctx.vertices.size() * sizeof(Vertex));
    std::memcpy(mapped_indices, draw_ctx.indices.data(), draw_ctx.indices.size() * sizeof(uint16_t));

    renderer.set_proj(draw_ctx.proj);

    glClearColor(draw_ctx.clear_color.r, draw_ctx.clear_color.g,
                 draw_ctx.clear_color.b, 1.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    uint32_t last_tex = NO_TEXTURE_ID;
    glActiveTexture(GL_TEXTURE0);

    float sc = backend_window->scale;
    for(auto cmd : draw_ctx.cmds) {
        lil_rect s = {
            (int)std::round(cmd.scissor.x * sc),
            (int)std::round(cmd.scissor.y * sc),
            (int)std::round(cmd.scissor.w * sc),
            (int)std::round(cmd.scissor.h * sc)
        };
        renderer.set_scissor(s);
        switch(cmd.type) {
        case CmdType::TRIANGLE:
            if(cmd.texture_id != NO_TEXTURE_ID && cmd.texture_id != last_tex) {
                glBindTexture(GL_TEXTURE_2D, cmd.texture_id);
                last_tex = cmd.texture_id;
            } else if (cmd.texture_id == NO_TEXTURE_ID && last_tex != NO_TEXTURE_ID) {
                glBindTexture(GL_TEXTURE_2D, 0);
                last_tex = NO_TEXTURE_ID;
            }

            glDrawElements(GL_TRIANGLES, cmd.count, GL_UNSIGNED_SHORT,
                           (void*) (cmd.first_index * sizeof(uint16_t)));
            break;
        case CmdType::LINE:
            if (last_tex != NO_TEXTURE_ID) {
                glBindTexture(GL_TEXTURE_2D, 0);
                last_tex = NO_TEXTURE_ID;
            }
            glDrawElements(GL_LINES, cmd.count, GL_UNSIGNED_SHORT,
                           (void*) (cmd.first_index * sizeof(uint16_t)));
            break;
        }
    }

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
