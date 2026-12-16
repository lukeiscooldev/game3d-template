#include "gfx/texture.hpp"

#include <algorithm>

Texture2D::~Texture2D() {
    destroy();
}

Texture2D::Texture2D(Texture2D&& other) noexcept
    : m_id(other.m_id) {
    other.m_id = 0;
}

Texture2D& Texture2D::operator=(Texture2D&& other) noexcept {
    if (this != &other) {
        destroy();
        m_id = other.m_id;
        other.m_id = 0;
    }
    return *this;
}

void Texture2D::destroy() {
    if (m_id != 0) {
        gl::DeleteTextures(1, &m_id);
        m_id = 0;
    }
}

void Texture2D::create_rgba(int width, int height, const uint8_t* pixels, bool repeat, bool linear) {
    destroy();
    gl::GenTextures(1, &m_id);
    gl::BindTexture(GL_TEXTURE_2D, m_id);

    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                      linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);

    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    gl::GenerateMipmap(GL_TEXTURE_2D);
    gl::BindTexture(GL_TEXTURE_2D, 0);
}

void Texture2D::bind(GLuint unit) const {
    gl::ActiveTexture(GL_TEXTURE0 + unit);
    gl::BindTexture(GL_TEXTURE_2D, m_id);
}

Texture2D Texture2D::make_white() {
    const uint8_t px[4] = {255, 255, 255, 255};
    Texture2D tex;
    tex.create_rgba(1, 1, px, true, false);
    return tex;
}

Texture2D Texture2D::make_checker(int size, int cells) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    const int step = std::max(1, size / cells);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool even = ((x / step) + (y / step)) % 2 == 0;
            const uint8_t v = even ? 235 : 175;
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4;
            data[idx + 0] = v;
            data[idx + 1] = v;
            data[idx + 2] = v;
            data[idx + 3] = 255;
        }
    }
    Texture2D tex;
    tex.create_rgba(size, size, data.data(), true, true);
    return tex;
}

Texture2D Texture2D::make_grid_tile(int size) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool border = (x < 3 || y < 3 || x >= size - 3 || y >= size - 3);
            const bool subGrid = (x % (size / 2) < 1 || y % (size / 2) < 1);
            uint8_t v = 230;
            if (border) {
                v = 135;
            } else if (subGrid) {
                v = 195;
            }
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4;
            data[idx + 0] = v;
            data[idx + 1] = v;
            data[idx + 2] = v;
            data[idx + 3] = 255;
        }
    }
    Texture2D tex;
    tex.create_rgba(size, size, data.data(), true, true);
    return tex;
}

Texture2D Texture2D::make_crate(int size) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    const int frame = std::max(6, size / 10);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool edge = (x < frame || y < frame || x >= size - frame || y >= size - frame);
            const bool diag = std::abs(x - y) < frame / 2;
            uint8_t v = 225;
            if (edge) {
                v = 155;
            } else if (diag) {
                v = 185;
            }
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4;
            data[idx + 0] = v;
            data[idx + 1] = v;
            data[idx + 2] = v;
            data[idx + 3] = 255;
        }
    }
    Texture2D tex;
    tex.create_rgba(size, size, data.data(), true, true);
    return tex;
}
