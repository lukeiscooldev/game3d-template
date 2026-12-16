#include "gfx/texture.hpp"

#include <algorithm>
#include <cmath>

namespace {
uint8_t hash_noise(int x, int y) {
    uint32_t h = static_cast<uint32_t>(x * 374761393 + y * 668265263);
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<uint8_t>((h ^ (h >> 16)) & 0xFFu);
}
} // namespace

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
                      linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST);
    gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);

    gl::TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    if (linear) {
        gl::GenerateMipmap(GL_TEXTURE_2D);
    }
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

Texture2D Texture2D::make_asphalt(int size) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const uint8_t n = hash_noise(x, y);
            const uint8_t v = static_cast<uint8_t>(160 + (n % 40));
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4;
            data[idx + 0] = v;
            data[idx + 1] = v;
            data[idx + 2] = static_cast<uint8_t>(std::min(255, v + 5));
            data[idx + 3] = 255;
        }
    }
    Texture2D tex;
    tex.create_rgba(size, size, data.data(), true, true);
    return tex;
}

Texture2D Texture2D::make_road_stripe(int size) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    const int mid = size / 2;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool dash = std::abs(x - mid) < 4 && (y % (size / 2) < size / 4);
            const uint8_t n = hash_noise(x, y);
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4;
            if (dash) {
                data[idx + 0] = 245;
                data[idx + 1] = 215;
                data[idx + 2] = 95;
            } else {
                const uint8_t v = static_cast<uint8_t>(165 + (n % 35));
                data[idx + 0] = v;
                data[idx + 1] = v;
                data[idx + 2] = static_cast<uint8_t>(std::min(255, v + 5));
            }
            data[idx + 3] = 255;
        }
    }
    Texture2D tex;
    tex.create_rgba(size, size, data.data(), true, true);
    return tex;
}

Texture2D Texture2D::make_sidewalk(int size) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    const int cell = std::max(16, size / 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool seam = (x % cell < 2 || y % cell < 2);
            const uint8_t n = hash_noise(x, y);
            const uint8_t v = seam ? 155 : static_cast<uint8_t>(210 + (n % 22));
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

Texture2D Texture2D::make_building_facade(int size) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    const int cell = std::max(16, size / 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const int lx = x % cell;
            const int ly = y % cell;
            const bool window = (lx >= 4 && lx < cell - 4 && ly >= 4 && ly < cell - 5);
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4;
            if (window) {
                const bool lit = ((x / cell + y / cell) % 3 == 0);
                data[idx + 0] = lit ? 235 : 115;
                data[idx + 1] = lit ? 230 : 145;
                data[idx + 2] = lit ? 185 : 175;
            } else {
                data[idx + 0] = 215;
                data[idx + 1] = 215;
                data[idx + 2] = 220;
            }
            data[idx + 3] = 255;
        }
    }
    Texture2D tex;
    tex.create_rgba(size, size, data.data(), true, true);
    return tex;
}

Texture2D Texture2D::make_barrel(int size) {
    std::vector<uint8_t> data(static_cast<size_t>(size) * size * 4);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const bool rib = (y > size / 4 - 4 && y < size / 4 + 4) ||
                             (y > (size * 3) / 4 - 4 && y < (size * 3) / 4 + 4);
            const bool hazard = (y > size / 2 - 10 && y < size / 2 + 10) && (((x / 12) + (y / 12)) % 2 == 0);
            const size_t idx = (static_cast<size_t>(y) * size + x) * 4;
            if (rib) {
                data[idx + 0] = 135;
                data[idx + 1] = 135;
                data[idx + 2] = 140;
            } else if (hazard) {
                data[idx + 0] = 245;
                data[idx + 1] = 210;
                data[idx + 2] = 70;
            } else {
                data[idx + 0] = 225;
                data[idx + 1] = 225;
                data[idx + 2] = 225;
            }
            data[idx + 3] = 255;
        }
    }
    Texture2D tex;
    tex.create_rgba(size, size, data.data(), true, true);
    return tex;
}
