#include <agt/gl/atlas.hpp>
#include <glbinding/gl/gl.h>
#include <algorithm>
#include <dwhbll/console/Logging.h>

using namespace gl;

namespace agt::gl {

TextureAtlas::TextureAtlas(uint32_t width, uint32_t height)
    : atlas_w(width), atlas_h(height) {
    glGenTextures(1, &tex_id);
    glBindTexture(GL_TEXTURE_2D, tex_id);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, atlas_w, atlas_h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

TextureAtlas::~TextureAtlas() {
    glDeleteTextures(1, &tex_id);
}

draw::TextureHandle TextureAtlas::add_texture(uint32_t w, uint32_t h, const void* data) {
    dwhbll::console::trace("Adding texture to atlas");
    if (current_x + w + padding > atlas_w) {
        current_x = 0;
        current_y += row_h + padding;
        row_h = 0;
    }

    if (current_y + h + padding > atlas_h) {
        // Atlas full
        return draw::TextureHandle::invalid();
    }

    rect rect = { current_x, current_y, 0, w, h };

    glBindTexture(GL_TEXTURE_2D, tex_id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, rect.x, rect.y, rect.w, rect.h, GL_RGBA,
                    GL_UNSIGNED_BYTE, data);

    current_x += w + padding;
    row_h = std::max(row_h, h);

    draw::TextureHandle handle;
    handle.id = tex_id;
    handle.uv0 = { (float)rect.x / atlas_w, (float)rect.y / atlas_h };
    handle.uv1 = { (float)(rect.x + rect.w) / atlas_w, (float)(rect.y + rect.h) / atlas_h };

    return handle;
}

} // namespace agt::gl
