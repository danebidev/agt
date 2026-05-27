#pragma once

#include <agt/ui/draw.hpp>
#include <cstdint>

namespace agt::backend {

class Renderer {
public:
    virtual ~Renderer() = default;

    virtual draw::TextureHandle create_texture(uint32_t w, uint32_t h, const void* data) = 0;
    virtual draw::TextureHandle create_atlas_texture(uint32_t w, uint32_t h, const void* data) = 0;
    virtual void delete_texture(draw::TextureHandle handle) = 0;
};

} // namespace agt::backend
