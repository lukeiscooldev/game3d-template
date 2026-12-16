#include "core/window.hpp"
#include "core/gl_api.hpp"

#include <cstdio>

Window::~Window() {
    shutdown();
}

bool Window::try_create_context(bool gles, int major, int minor, int profileMask) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profileMask);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI;
#ifdef __ANDROID__
    flags |= SDL_WINDOW_FULLSCREEN;
#else
    flags |= SDL_WINDOW_RESIZABLE;
#endif

    m_window = SDL_CreateWindow(
        "3D Game Template",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        m_width,
        m_height,
        flags
    );
    if (!m_window) {
        return false;
    }

    m_glContext = SDL_GL_CreateContext(m_window);
    if (!m_glContext) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
        return false;
    }

    m_isGles = gles;
    return true;
}

bool Window::init(const std::string& title, int width, int height) {
    m_width = width;
    m_height = height;

    // Keep touch events separate from synthesized mouse events so multi-touch works cleanly.
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::fprintf(stderr, "[Window] SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

#ifdef __ANDROID__
    // Android uses OpenGL ES 3.0 natively
    bool created = try_create_context(true, 3, 0, SDL_GL_CONTEXT_PROFILE_ES);
#else
    // Try Desktop OpenGL 3.3 Core first, then fall back to OpenGL ES 3.0.
    bool created = try_create_context(false, 3, 3, SDL_GL_CONTEXT_PROFILE_CORE);
    if (!created) {
        std::fprintf(stderr, "[Window] GL 3.3 Core unavailable (%s), trying OpenGL ES 3.0...\n", SDL_GetError());
        created = try_create_context(true, 3, 0, SDL_GL_CONTEXT_PROFILE_ES);
    }
#endif

    if (!created) {
        std::fprintf(stderr, "[Window] Failed to create OpenGL 3.3 or ES 3.0 context: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetWindowTitle(m_window, title.c_str());

    if (!gl::load_api()) {
        std::fprintf(stderr, "[Window] Failed to load required OpenGL entry points.\n");
        return false;
    }

    // Query actual drawable size (handles HiDPI)
    SDL_GL_GetDrawableSize(m_window, &m_width, &m_height);
    gl::Viewport(0, 0, m_width, m_height);

    // Enable VSync if available (best effort)
    if (SDL_GL_SetSwapInterval(1) != 0) {
        SDL_GL_SetSwapInterval(0);
    }

    const char* vendor = reinterpret_cast<const char*>(gl::GetString(GL_VENDOR));
    const char* renderer = reinterpret_cast<const char*>(gl::GetString(GL_RENDERER));
    const char* version = reinterpret_cast<const char*>(gl::GetString(GL_VERSION));
    std::printf("[GL] Backend: %s | Vendor: %s | Renderer: %s | Version: %s\n",
                m_isGles ? "OpenGL ES 3.0" : "OpenGL 3.3 Core",
                vendor ? vendor : "unknown",
                renderer ? renderer : "unknown",
                version ? version : "unknown");

    return true;
}

void Window::shutdown() {
    if (m_glContext) {
        SDL_GL_DeleteContext(m_glContext);
        m_glContext = nullptr;
    }
    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    SDL_Quit();
}

void Window::swap_buffers() {
    if (m_window) {
        SDL_GL_SwapWindow(m_window);
    }
}

void Window::set_title(const std::string& title) {
    if (m_window) {
        SDL_SetWindowTitle(m_window, title.c_str());
    }
}

void Window::handle_resize(int width, int height) {
    if (m_window) {
        SDL_GL_GetDrawableSize(m_window, &m_width, &m_height);
    } else {
        m_width = width;
        m_height = height;
    }
    if (m_width > 0 && m_height > 0) {
        gl::Viewport(0, 0, m_width, m_height);
    }
}
