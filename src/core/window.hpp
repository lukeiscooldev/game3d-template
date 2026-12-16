#pragma once

#include <SDL.h>
#include <string>

/// Manages the SDL2 window and OpenGL 3.3 Core / OpenGL ES 3.0 context.
class Window {
public:
    Window() = default;
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool init(const std::string& title, int width, int height);
    void shutdown();

    void swap_buffers();
    void set_title(const std::string& title);
    void handle_resize(int width, int height);

    int width() const { return m_width; }
    int height() const { return m_height; }
    float aspect() const {
        return m_height > 0 ? static_cast<float>(m_width) / static_cast<float>(m_height) : 1.0f;
    }
    bool is_gles() const { return m_isGles; }
    SDL_Window* handle() const { return m_window; }

private:
    bool try_create_context(bool gles, int major, int minor, int profileMask);

    SDL_Window* m_window = nullptr;
    SDL_GLContext m_glContext = nullptr;
    int m_width = 1280;
    int m_height = 720;
    bool m_isGles = false;
};
