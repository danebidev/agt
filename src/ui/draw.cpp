#include <agt/ui/draw.hpp>

#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>

#include <glm/matrix.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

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

DrawCtx::DrawCtx(glm::vec2 size_) {
    update_size(size_);
    scissor_stack.push_back({0, 0, (int)size.x, (int)size.y});
}

void DrawCtx::update_size(glm::vec2 size_) {
    if(size == size_)
        return;
    size = size_;
    proj = glm::ortho(0.0f, size.x, size.y, 0.0f, -100.0f, 100.0f);
    if (!scissor_stack.empty()) {
        scissor_stack[0] = {0, 0, (int)size.x, (int)size.y};
    }
}

void DrawCtx::set_clear_color(glm::vec3 color) {
    clear_color = color;
}

void DrawCtx::push_scissor(lil_rect rect) {
    lil_rect current = get_current_scissor();

    int x1 = std::max(current.x, rect.x);
    int y1 = std::max(current.y, rect.y);
    int x2 = std::min(current.x + current.w, rect.x + rect.w);
    int y2 = std::min(current.y + current.h, rect.y + rect.h);

    int w = std::max(0, x2 - x1);
    int h = std::max(0, y2 - y1);

    scissor_stack.push_back({x1, y1, w, h});
}

void DrawCtx::pop_scissor() {
    ASSERT(scissor_stack.size() > 1);
    scissor_stack.pop_back();
}

lil_rect DrawCtx::get_current_scissor() const {
    return scissor_stack.back();
}

void DrawCtx::add_line(const Vertex &v1, const Vertex &v2) {
    uint16_t base = static_cast<uint16_t>(vertices.size());
    vertices.push_back(v1);
    vertices.push_back(v2);

    indices.push_back(base);
    indices.push_back(base + 1);

    lil_rect current_scissor = get_current_scissor();

    if (!cmds.empty() && cmds.back().type == CmdType::LINE &&
        cmds.back().texture_id == NO_TEXTURE_ID &&
        cmds.back().scissor == current_scissor) {
        cmds.back().count += 2;
    } else {
        cmds.push_back(DrawCmd {
            .type = CmdType::LINE,
            .count = 2,
            .first_index = indices.size() - 2,
            .texture_id = NO_TEXTURE_ID,
            .scissor = current_scissor
        });
    }
}

void DrawCtx::add_triangle(const Vertex &v1, const Vertex &v2, const Vertex &v3, TextureHandle tex) {
    uint16_t base = static_cast<uint16_t>(vertices.size());
    vertices.push_back(v1);
    vertices.push_back(v2);
    vertices.push_back(v3);

    indices.push_back(base);
    indices.push_back(base + 1);
    indices.push_back(base + 2);

    lil_rect current_scissor = get_current_scissor();

    if (!cmds.empty() && cmds.back().type == CmdType::TRIANGLE &&
        cmds.back().texture_id == tex.id &&
        cmds.back().scissor == current_scissor) {
        cmds.back().count += 3;
    } else {
        cmds.push_back(DrawCmd {
            .type = CmdType::TRIANGLE,
            .count = 3,
            .first_index = indices.size() - 3,
            .texture_id = tex.id,
            .scissor = current_scissor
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

void DrawCtx::add_rect_fill(glm::vec3 pos, glm::vec2 size, glm::vec3 color, TextureHandle tex) {
    uint16_t base = static_cast<uint16_t>(vertices.size());

    float texWeight = tex.is_valid() ? 1.0f : 0.0f;

    vertices.push_back(Vertex { { pos.x, pos.y, pos.z }, color, { tex.uv0.x, tex.uv0.y }, texWeight });
    vertices.push_back(Vertex { { pos.x + size.x, pos.y, pos.z }, color, { tex.uv1.x, tex.uv0.y }, texWeight });
    vertices.push_back(Vertex { { pos.x + size.x, pos.y + size.y, pos.z }, color, { tex.uv1.x, tex.uv1.y }, texWeight });
    vertices.push_back(Vertex { { pos.x, pos.y + size.y, pos.z }, color, { tex.uv0.x, tex.uv1.y }, texWeight });

    indices.push_back(base);
    indices.push_back(base + 1);
    indices.push_back(base + 2);
    indices.push_back(base + 2);
    indices.push_back(base + 3);
    indices.push_back(base);

    lil_rect current_scissor = get_current_scissor();

    if (!cmds.empty() && cmds.back().type == CmdType::TRIANGLE &&
        cmds.back().texture_id == tex.id &&
        cmds.back().scissor == current_scissor) {
        cmds.back().count += 6;
    } else {
        cmds.push_back(DrawCmd {
            .type = CmdType::TRIANGLE,
            .count = 6,
            .first_index = indices.size() - 6,
            .texture_id = tex.id,
            .scissor = current_scissor
        });
    }
}

} // namespace agt::draw
