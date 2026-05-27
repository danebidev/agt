#include <agt/gl/gl.hpp>

#include <agt/ui/draw.hpp>

#include <dwhbll/console/debug.hpp>
#include <dwhbll/console/Logging.h>
#include <glbinding/glbinding.h>

#include <EGL/eglext.h>

using namespace ::gl;
using namespace dwhbll::console;
using namespace dwhbll::debug;

namespace agt::gl {

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"

inline const ::gl::GLchar shapesVertSource[] = {
    #embed "shaders/vert.glsl"
    , '\0'
};

inline const ::gl::GLchar shapesFragSource[] = {
    #embed "shaders/frag.glsl"
    , '\0'
};

#pragma clang diagnostic pop


#ifndef NDEBUG
std::string source_to_str(GLenum source) {
    switch(source) {
        case GL_DEBUG_SOURCE_API: return "API";
        case GL_DEBUG_SOURCE_WINDOW_SYSTEM: return "WM";
        case GL_DEBUG_SOURCE_SHADER_COMPILER: return "SHADER_COMP";
        case GL_DEBUG_SOURCE_THIRD_PARTY: return "THIRD_PARTY";
        case GL_DEBUG_SOURCE_APPLICATION: return "APP";
        case GL_DEBUG_SOURCE_OTHER: return "OTHER";
    }

    dwhbll::debug::unreachable();
}

std::string type_to_str(GLenum type) {
    switch(type) {
        case GL_DEBUG_TYPE_ERROR: return "ERROR";
        case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "DEPRECATED";
        case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR: return "UB";
        case GL_DEBUG_TYPE_PORTABILITY: return "PORTABILITY";
        case GL_DEBUG_TYPE_PERFORMANCE: return "PERFORMANCE";
        case GL_DEBUG_TYPE_MARKER: return "MARKER";
        case GL_DEBUG_TYPE_PUSH_GROUP: return "PUSH_GROUP";
        case GL_DEBUG_TYPE_POP_GROUP: return "POP_GROUP";
        case GL_DEBUG_TYPE_OTHER: return "OTHER";
    }

    dwhbll::debug::unreachable();
}

void gl_debug(GLenum source, GLenum type, GLuint id, GLenum severity,
              GLsizei length, const GLchar* message, const void* userParam) {
    switch(severity) {
    case GLenum::GL_DEBUG_SEVERITY_HIGH:
        panic("OpenGL ERROR\ntype: {}\nSource: {}\n\n{}", type_to_str(type),
                             source_to_str(source), message);
        break;
    case GLenum::GL_DEBUG_SEVERITY_MEDIUM:
        warn("OpenGL WARNING\ntype: {}\nSource: {}\n\n{}", type_to_str(type),
                             source_to_str(source), message);
        break;
    case GLenum::GL_DEBUG_SEVERITY_LOW:
        debug("OpenGL Debug\ntype: {}\nSource: {}\n\n{}", type_to_str(type),
                             source_to_str(source), message);
        break;
    case GLenum::GL_DEBUG_SEVERITY_NOTIFICATION:
        debug("OpenGL Info\ntype: {}\nSource: {}\n\n{}", type_to_str(type),
                             source_to_str(source), message);
        break;
    }
}

std::string egl_error_to_str(EGLenum error) {
    switch (error) {
        case EGL_SUCCESS: return "SUCCESS";
        case EGL_NOT_INITIALIZED: return "NOT_INITIALIZED";
        case EGL_BAD_ACCESS: return "BAD_ACCESS";
        case EGL_BAD_ALLOC: return "BAD_ALLOC";
        case EGL_BAD_ATTRIBUTE: return "BAD_ATTRIBUTE";
        case EGL_BAD_CONFIG: return "BAD_CONFIG";
        case EGL_BAD_CONTEXT: return "BAD_CONTEXT";
        case EGL_BAD_CURRENT_SURFACE: return "BAD_CURRENT_SURFACE";
        case EGL_BAD_DISPLAY: return "BAD_DISPLAY";
        case EGL_BAD_MATCH: return "BAD_MATCH";
        case EGL_BAD_NATIVE_PIXMAP: return "BAD_NATIVE_PIXMAP";
        case EGL_BAD_NATIVE_WINDOW: return "BAD_NATIVE_WINDOW";
        case EGL_BAD_PARAMETER: return "BAD_PARAMETER";
        case EGL_BAD_SURFACE: return "BAD_SURFACE";
        case EGL_CONTEXT_LOST: return "CONTEXT_LOST";
    }
    dwhbll::debug::unreachable();
}

std::string egl_msg_type_to_str(EGLint type) {
    switch (type) {
        case EGL_DEBUG_MSG_CRITICAL_KHR: return "CRITICAL";
        case EGL_DEBUG_MSG_ERROR_KHR: return "ERROR";
        case EGL_DEBUG_MSG_WARN_KHR: return "WARN";
        case EGL_DEBUG_MSG_INFO_KHR: return "INFO";
    }
    dwhbll::debug::unreachable();
}


void egl_debug(EGLenum error, const char *command, EGLint messageType,
               EGLLabelKHR threadLabel, EGLLabelKHR objectLabel,
               const char* message) {
    const auto err  = egl_error_to_str(error);
    const auto type = egl_msg_type_to_str(messageType);

    switch (messageType) {
    case EGL_DEBUG_MSG_CRITICAL_KHR:
        panic("EGL CRITICAL\nerror: {} (0x{:X})\ncmd: {}\n\n{}",
              err, error, command, message);
        break;

    case EGL_DEBUG_MSG_ERROR_KHR:
        panic("EGL ERROR\nerror: {} (0x{:X})\ncmd: {}\n\n{}",
              err, error, command, message);
        break;

    case EGL_DEBUG_MSG_WARN_KHR:
        warn("EGL WARNING\nerror: {} (0x{:X})\ncmd: {}\n\n{}",
             err, error, command, message);
        break;

    case EGL_DEBUG_MSG_INFO_KHR:
        debug("EGL INFO\nerror: {} (0x{:X})\ncmd: {}\n\n{}",
              err, error, command, message);
        break;

    default:
        debug("EGL UNKNOWN\nerror: {} (0x{:X})\ntype: {}\ncmd: {}\n\n{}",
              err, error, type, command, message);
        break;
    }
}

PFNEGLDEBUGMESSAGECONTROLKHRPROC eglDebugMessageControlKHR;
#endif

Renderer::Renderer(backend::Backend& backend_, utils::EventLoop& el)
    : backend(backend_), running(false) {
    TRACE_FUNC();

    egl_display = eglGetDisplay((EGLNativeDisplayType) backend.native_display());
    if(egl_display == EGL_NO_DISPLAY)
        panic("egl: failed to create display");

    if(!eglInitialize(egl_display, NULL, NULL))
        panic("egl: failed to initialize");

    eglBindAPI(EGL_OPENGL_API);

#ifndef NDEBUG
    EGLAttrib debug_attribs[] = {
        EGL_DEBUG_MSG_CRITICAL_KHR, EGL_TRUE,
        EGL_DEBUG_MSG_ERROR_KHR, EGL_TRUE,
        EGL_DEBUG_MSG_WARN_KHR, EGL_TRUE,
        EGL_DEBUG_MSG_INFO_KHR, EGL_TRUE,
        EGL_NONE
    };
    eglDebugMessageControlKHR = (PFNEGLDEBUGMESSAGECONTROLKHRPROC)(eglGetProcAddress("eglDebugMessageControlKHR"));
    if(eglDebugMessageControlKHR)
        eglDebugMessageControlKHR(egl_debug, debug_attribs);
#endif

    EGLint num_config;
    // Some drivers require a surface to be bound for opengl to actually work
    // so we create a 1x1 pbuffer as an hack, since it's convenient being able
    // to load gl function pointers and create shader programing here.
    // Some drivers don't support pbuffers with the wayland backend, in those
    // cases we just use no surface and hope.
    EGLint config_attribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT | EGL_PBUFFER_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_NONE
    };
    eglChooseConfig(egl_display, config_attribs, &egl_config, 1, &num_config);
    bool pbuffer_hack = num_config == 1;
    if(!pbuffer_hack) {
        EGLint config_attribs[] = {
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_RED_SIZE, 8,
            EGL_GREEN_SIZE, 8,
            EGL_BLUE_SIZE, 8,
            EGL_ALPHA_SIZE, 8,
            EGL_DEPTH_SIZE, 8,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
            EGL_NONE
        };
        eglChooseConfig(egl_display, config_attribs, &egl_config, 1, &num_config);
        ASSERT(num_config == 1);
    }

    EGLint ctx_attribs[] = {
        EGL_CONTEXT_MAJOR_VERSION, 4,
        EGL_CONTEXT_MINOR_VERSION, 4,
        EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,
#ifndef NDEBUG
        EGL_CONTEXT_OPENGL_DEBUG, EGL_TRUE,
#endif
        EGL_NONE
    };
    egl_context = eglCreateContext(egl_display, egl_config, EGL_NO_CONTEXT, ctx_attribs);

    if(pbuffer_hack) {
        trace("egl: not using 1x1 pbuffer");
        EGLint pbuffer_attribs[] = {
            EGL_WIDTH, 1,
            EGL_HEIGHT, 1,
            EGL_NONE,
        };

        EGLSurface egl_surface = eglCreatePbufferSurface(
            egl_display,
            egl_config,
            pbuffer_attribs
        );

        if (egl_surface == EGL_NO_SURFACE)
            panic("egl: failed to create pbuffer surface");

        if (!eglMakeCurrent(egl_display, egl_surface, egl_surface, egl_context))
            panic("egl: eglMakeCurrent failed");
    }
    else {
        trace("egl: not using 1x1 pbuffer hack");
        if (!eglMakeCurrent(egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, egl_context))
            panic("egl: eglMakeCurrent failed");
    }

    TRACE_FUNC("loading gl func pointers");
    glbinding::initialize(eglGetProcAddress, false);

    ::gl::glEnable(GL_BLEND);
    ::gl::glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    ::gl::glEnable(GL_DEPTH_TEST);
    ::gl::glDepthFunc(GL_LEQUAL);
    ::gl::glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

#ifndef NDEBUG
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(&gl_debug, NULL);
#endif

    shader = std::make_unique<Shader>(gl::shapesVertSource, gl::shapesFragSource);
    atlas = std::make_unique<TextureAtlas>(2048, 2048);
}

Renderer::~Renderer() {
    glUseProgram(0);
    shader.reset();
    atlas.reset();
    eglMakeCurrent(egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(egl_display, egl_context);
    eglTerminate(egl_display);
}

void Renderer::make_current(EGLSurface surface) {
    eglMakeCurrent(egl_display, surface, surface, egl_context);
}

void Renderer::set_proj(const glm::mat4& proj) {
    if (current_proj != proj) {
        shader->use();
        shader->setmat4("proj", proj);
        current_proj = proj;
    }
}

void Renderer::set_viewport(const lil_rect& rect) {
    if(current_viewport != rect) {
        glViewport(rect.x, rect.y, rect.w, rect.h);
        current_viewport = { rect.x, rect.y, rect.w, rect.h };
    }
}

void Renderer::set_scissor(const lil_rect& rect) {
    if (current_scissor != rect) {
        if (rect.x == 0 && rect.y == 0 && rect.w == current_viewport.w && rect.h == current_viewport.h)
            glDisable(GL_SCISSOR_TEST);
        else {
            glEnable(GL_SCISSOR_TEST);
            // gl has bottom-left origin, we have top-left
            glScissor(rect.x, current_viewport.h - (rect.y + rect.h), rect.w, rect.h);
        }
        current_scissor = rect;
    }
}

draw::TextureHandle Renderer::create_texture(uint32_t w, uint32_t h, const void* data) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return { id, {0.0f, 0.0f}, {1.0f, 1.0f} };
}

draw::TextureHandle Renderer::create_atlas_texture(uint32_t w, uint32_t h, const void* data) {
    auto handle = atlas->add_texture(w, h, data);
    if (handle.is_valid())
        return handle;

    // TODO: Maybe find a better way? idk
    warn("Atlas full, fallback to atlas");
    return create_texture(w, h, data);
}

void Renderer::delete_texture(draw::TextureHandle handle) {
    // atlas textures will get deleted with the atlas
    if (handle.id != 0 && handle.id != draw::NO_TEXTURE_ID && handle.id != atlas->get_gl_id())
        glDeleteTextures(1, &handle.id);
}

} // namespace agt::gl
