#pragma once

#include <agt/ui/ui.hpp>
#include <agt/gl/shaders.hpp>
#include <agt/backend/wl.hpp>

#include <EGL/egl.h>

#include <agt/backend/renderer.hpp>
#include <agt/gl/atlas.hpp>

namespace agt::gl {

class Renderer : public backend::Renderer {
public:
    // TODO: might want to move this somewhere else?
    std::unique_ptr<Shader> shader;

    Renderer(backend::Backend& backend_, utils::EventLoop& el);
    ~Renderer();

    void make_current(EGLSurface surface);
    void set_proj(const glm::mat4& proj);
    void set_viewport(const lil_rect& rect);
    void set_scissor(const lil_rect& rect);

    EGLDisplay display() { return egl_display; };
    EGLConfig config() { return egl_config; };
    EGLContext context() { return egl_context; };

    draw::TextureHandle create_texture(uint32_t w, uint32_t h, const void* data) override;
    draw::TextureHandle create_atlas_texture(uint32_t w, uint32_t h, const void* data) override;
    void delete_texture(draw::TextureHandle handle) override;

private:
    backend::Backend& backend;
    bool running;

    EGLDisplay egl_display;
    EGLConfig egl_config;
    EGLContext egl_context;

    glm::mat4 current_proj = {};
    lil_rect current_viewport = {-1, -1, -1, -1};
    lil_rect current_scissor = {-1, -1, -1, -1};

    std::unique_ptr<TextureAtlas> atlas;
};

class Window {
private:
    Renderer& renderer;
    backend::Window* backend_window;
    ui::UIRoot& ui_root;

    EGLSurface egl_surface = nullptr;

    bool init_done = false;

    ::gl::GLuint vao;
    ::gl::GLuint vbo;
    ::gl::GLuint ebo;

    draw::Vertex* mapped_vertices = nullptr;
    uint16_t* mapped_indices = nullptr;
    size_t vbo_size = 0;
    size_t ebo_size = 0;

    void frame(uint32_t diff_time);
    void init_buffers(size_t v_size, size_t i_size);

public:
    Window(Renderer& rendering, backend::Window* window, ui::UIRoot& ui_root);
    ~Window();

    void make_current();
};

} // namespace agt::gl
