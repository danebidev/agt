#pragma once

#include <glbinding/gl/gl.h>
#include <glm/ext/matrix_float4x4.hpp>
#include <unordered_map>

namespace agt::gl {

class Shader {
private:
    ::gl::GLuint shader_prog = 0;

    void release();
    std::unordered_map<std::string, int> uniform_locs;

public:
    Shader(std::string_view vertex_shader, std::string_view fragment_shader);
    ~Shader();

    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;

    Shader(Shader &&other) : shader_prog(other.shader_prog) {
        other.shader_prog = 0;
    }

    Shader &operator=(Shader &&other) {
        if(this != &other) {
            other.release();
            shader_prog = other.shader_prog;
            other.shader_prog = 0;
        }
        return *this;
    }

    ::gl::GLuint get() const { return shader_prog; }
    void use() const;

    int get_uniform_loc(const std::string& name);

    // Shader::use should be called before this
    void setmat4(const std::string& name, glm::mat4 mat);
    // TODO: other types
};

}
