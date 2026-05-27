#pragma once

#include <agt/backend/renderer.hpp>
#include <agt/ui/utils.hpp>
#include <glbinding/gl/gl.h>

namespace agt::gl {

class TextureAtlas {
public:
    TextureAtlas(uint32_t width, uint32_t height);
    ~TextureAtlas();

    draw::TextureHandle add_texture(uint32_t w, uint32_t h, const void* data);

    ::gl::GLuint get_gl_id() const { return tex_id; }

private:
    uint32_t atlas_w, atlas_h;
    ::gl::GLuint tex_id;

    uint32_t current_x = 0;
    uint32_t current_y = 0;
    uint32_t row_h = 0;

    static constexpr uint32_t padding = 1;
};

} // namespace agt::gl
