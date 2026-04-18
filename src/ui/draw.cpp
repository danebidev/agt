#include <agt/ui/draw.hpp>

#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>

#include <algorithm>
#include <glm/matrix.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glbinding/gl43/gl.h>

namespace agt::draw {

size_t DrawCtx::add_vertex(Vertex& v) {
    vertices.push_back(v);
    return vertices.size() - 1;
}

std::vector<size_t> DrawCtx::add_vertices(const std::vector<Vertex>& v) {
    std::vector<size_t> pos;
    pos.reserve(v.size());
    size_t start = vertices.size();
    for (size_t i = 0; i < v.size(); ++i) {
        vertices.push_back(v[i]);
        pos.push_back(start + i);
    }
    return pos;
}

DrawCtx::DrawCtx(glm::vec2 size_)
    : ctx_changed(true) {
    update_size(size_);
}

void DrawCtx::finish_frame() const {
    textures.erase(std::remove_if(textures.begin(), textures.end(), [](Texture& tex) {
        return tex.status == Texture::Status::DELETE;
    }), textures.end());
    ctx_changed = false;
}

void DrawCtx::update_size(glm::vec2 size_) {
    if(size == size_)
        return;
    size = size_;
    proj = glm::ortho(0.0f, size.x, size.y, 0.0f, -100.0f, 100.0f);
    ctx_changed = true;
}

void DrawCtx::set_clear_color(glm::vec3 color) {
    clear_color = color;
}

void DrawCtx::add_line(const Vertex &v1, const Vertex &v2) {
    uint16_t base = static_cast<uint16_t>(vertices.size());
    vertices.push_back(v1);
    vertices.push_back(v2);

    indices.push_back(base);
    indices.push_back(base + 1);

    if (!cmds.empty() && cmds.back().type == CmdType::LINE && cmds.back().texture == -1) {
        cmds.back().count += 2;
    } else {
        cmds.push_back(DrawCmd {
            .type = CmdType::LINE,
            .count = 2,
            .first_index = indices.size() - 2,
            .texture = -1
        });
    }
}

void DrawCtx::add_triangle(const Vertex &v1, const Vertex &v2, const Vertex &v3, int32_t tex) {
    uint16_t base = static_cast<uint16_t>(vertices.size());
    vertices.push_back(v1);
    vertices.push_back(v2);
    vertices.push_back(v3);

    indices.push_back(base);
    indices.push_back(base + 1);
    indices.push_back(base + 2);

    if (!cmds.empty() && cmds.back().type == CmdType::TRIANGLE && cmds.back().texture == tex) {
        cmds.back().count += 3;
    } else {
        cmds.push_back(DrawCmd {
            .type = CmdType::TRIANGLE,
            .count = 3,
            .first_index = indices.size() - 3,
            .texture = tex
        });
    }
}

void DrawCtx::add_rect(glm::vec3 pos, glm::vec2 size, glm::vec3 color) {
    glm::vec2 p0 = { pos.x, pos.y };
    glm::vec2 p1 = { pos.x + size.x, pos.y };
    glm::vec2 p2 = { pos.x + size.x, pos.y + size.y };
    glm::vec2 p3 = { pos.x, pos.y + size.y };

    Vertex v0 { { p0.x, p0.y, pos.z }, color, { 0, 0 }, 0.0f };
    Vertex v1 { { p1.x, p1.y, pos.z }, color, { 1, 0 }, 0.0f };
    Vertex v2 { { p2.x, p2.y, pos.z }, color, { 1, 1 }, 0.0f };
    Vertex v3 { { p3.x, p3.y, pos.z }, color, { 0, 1 }, 0.0f };

    add_line(v0, v1);
    add_line(v1, v2);
    add_line(v2, v3);
    add_line(v3, v0);
}

void DrawCtx::add_rect_fill(glm::vec3 pos, glm::vec2 size, glm::vec3 color, int32_t tex) {
    uint16_t base = static_cast<uint16_t>(vertices.size());

    float texWeight = tex == -1 ? 0.0f : 1.0f;

    vertices.push_back(Vertex { { pos.x, pos.y, pos.z }, color, { 0, 0 }, texWeight });
    vertices.push_back(Vertex { { pos.x + size.x, pos.y, pos.z }, color, { 1, 0 }, texWeight });
    vertices.push_back(Vertex { { pos.x + size.x, pos.y + size.y, pos.z }, color, { 1, 1 }, texWeight });
    vertices.push_back(Vertex { { pos.x, pos.y + size.y, pos.z }, color, { 0, 1 }, texWeight });

    indices.push_back(base);
    indices.push_back(base + 1);
    indices.push_back(base + 2);
    indices.push_back(base + 2);
    indices.push_back(base + 3);
    indices.push_back(base);

    if (!cmds.empty() && cmds.back().type == CmdType::TRIANGLE && cmds.back().texture == tex) {
        cmds.back().count += 6;
    } else {
        cmds.push_back(DrawCmd {
            .type = CmdType::TRIANGLE,
            .count = 6,
            .first_index = indices.size() - 6,
            .texture = tex
        });
    }
}

} // namespace agt::draw
