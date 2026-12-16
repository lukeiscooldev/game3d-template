#pragma once

#include "core/gl_api.hpp"
#include <cstdint>
#include <vector>

/// 2D GPU texture with procedural generators for dependency-free prototyping.
class Texture2D {
public:
    Texture2D() = default;
    ~Texture2D();

    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;
    Texture2D(Texture2D&& other) noexcept;
    Texture2D& operator=(Texture2D&& other) noexcept;

    void create_rgba(int width, int height, const uint8_t* pixels, bool repeat = true, bool linear = true);
    void destroy();
    void bind(GLuint unit = 0) const;

    static Texture2D make_white();
    static Texture2D make_checker(int size = 128, int cells = 4);
    static Texture2D make_grid_tile(int size = 128);
    static Texture2D make_crate(int size = 128);
    static Texture2D make_asphalt(int size = 128);
    static Texture2D make_road_stripe(int size = 128);
    static Texture2D make_sidewalk(int size = 128);
    static Texture2D make_building_facade(int size = 128);
    static Texture2D make_barrel(int size = 128);

private:
    GLuint m_id = 0;
};
