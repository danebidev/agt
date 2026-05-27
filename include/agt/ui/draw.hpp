#pragma once

#include <agt/utils.hpp>
#include <glm/glm.hpp>
#include <vector>
#include <cstdint>

namespace agt::draw {

constexpr uint32_t NO_TEXTURE_ID = 0xffffffff;

struct TextureHandle {
    uint32_t id = NO_TEXTURE_ID;
    glm::vec2 uv0 = {0.0f, 0.0f};
    glm::vec2 uv1 = {1.0f, 1.0f};

    constexpr static TextureHandle invalid() {
        return { NO_TEXTURE_ID, {0,0}, {0,0} };
    }

    bool is_valid() const {
        return id != NO_TEXTURE_ID;
    }
};

struct Vertex {
    glm::vec3 pos;
    glm::vec3 color;
    glm::vec2 uv;
    float texWeight;

    friend bool operator==(const Vertex& lhs, const Vertex& rhs) {
        return lhs.pos == rhs.pos 
                && lhs.color == rhs.color 
                && lhs.uv == rhs.uv
                && lhs.texWeight == rhs.texWeight;
    }

    friend bool operator!=(const Vertex& lhs, const Vertex& rhs) { return !(lhs == rhs); }
};

enum class CmdType {
    TRIANGLE,
    LINE
};

struct DrawCmd {
    CmdType type;

    size_t count;
    size_t first_index;

    // Backend-specific texture ID. NO_TEXTURE_ID if no texture.
    uint32_t texture_id;

    lil_rect scissor;
};

/*
 * Contains all information necessary to draw a frame.
 */
struct DrawCtx {
private:
    size_t add_vertex(Vertex& v);
    std::vector<size_t> add_vertices(const std::vector<Vertex>& v);

    std::vector<lil_rect> scissor_stack;

public:
    glm::vec2 size;
    glm::mat4 proj;

    std::vector<DrawCmd> cmds;

    // The backend should clear the screen with
    // this color at start of every frame
    glm::vec3 clear_color; 

    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;

    void update_size(glm::vec2 size);

    DrawCtx(glm::vec2 size);

    void set_clear_color(glm::vec3 color);

    void push_scissor(lil_rect rect);
    void pop_scissor();
    lil_rect get_current_scissor() const;

    void add_line(const Vertex &v1, const Vertex &v2);
    void add_triangle(const Vertex &v1, const Vertex &v2, const Vertex &v3, TextureHandle tex = TextureHandle::invalid());

    void add_rect(glm::vec3 pos, glm::vec2 size, glm::vec3 color);
    void add_rect_fill(glm::vec3 pos, glm::vec2 size, glm::vec3 color, TextureHandle tex = TextureHandle::invalid());
};

} // namespace agt::draw
