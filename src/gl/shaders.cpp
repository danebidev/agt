#include <agt/gl/shaders.hpp>

#include <dwhbll/console/Logging.h>
#include <dwhbll/console/debug.hpp>
#include <glbinding/gl/gl.h>

using namespace gl;

namespace agt::gl {

void Shader::release() {
    if(shader_prog != 0) {
        TRACE_FUNC("releasing shader");
        glDeleteProgram(shader_prog);
        shader_prog = 0;
    }
}

Shader::Shader(std::string_view vertex_shader, std::string_view fragment_shader) {
    TRACE_FUNC("creating shader");
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    const char* source = vertex_shader.data();
    glShaderSource(vertex, 1, (GLchar**)&source, nullptr);
    glCompileShader(vertex);

    int succ;
    char message[512];
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &succ);
    if(!succ) {
        glGetShaderInfoLog(vertex, sizeof(message), nullptr, message);
        dwhbll::debug::panic(message);
    }

    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    source = fragment_shader.data();
    glShaderSource(fragment, 1, (GLchar**)&source, nullptr);
    glCompileShader(fragment);

    glGetShaderiv(fragment, GL_COMPILE_STATUS, &succ);
    if(!succ) {
        glGetShaderInfoLog(fragment, sizeof(message), nullptr, message);
        dwhbll::debug::panic(message);
    }

    shader_prog = glCreateProgram();
    if(!shader_prog)
        dwhbll::debug::panic("Failed to create shader program: {}", 
                             static_cast<uint>(glGetError()));

    glAttachShader(shader_prog, vertex);
    glAttachShader(shader_prog, fragment);
    glLinkProgram(shader_prog);

    glGetProgramiv(shader_prog, GL_LINK_STATUS, &succ);
    if(!succ) {
        glGetProgramInfoLog(shader_prog, sizeof(message), nullptr, message);
        dwhbll::debug::panic(message);
    }

    use();
    int loc = glGetUniformLocation(shader_prog, "tex");
    if (loc != -1)
        glUniform1i(loc, 0);
    else
        dwhbll::debug::panic("Failed to set tex unit");

    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

Shader::~Shader() {
    release();
}

void Shader::use() const {
    ASSERT(shader_prog != 0);
    glUseProgram(shader_prog);
}

int Shader::get_uniform_loc(const std::string& name) {
    auto it = uniform_locs.find(name);
    if(it != uniform_locs.end())
        return it->second;

    int loc = glGetUniformLocation(shader_prog, name.c_str());
    ASSERT(loc != -1);
    uniform_locs[name] = loc;
    return loc;
}

void Shader::setmat4(const std::string& name, glm::mat4 mat) {
    int loc = get_uniform_loc(name);
    glUniformMatrix4fv(loc, 1, GL_FALSE, &mat[0][0]);
}

}
