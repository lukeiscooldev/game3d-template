#pragma once

#include "gfx/texture.hpp"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <string_view>
#include <vector>

/// Built-in 5x7 bitmap font packed into a 128x64 RGBA texture atlas.
class BitmapFont {
public:
    void init();
    void destroy();

    const Texture2D& texture() const { return m_atlas; }

    struct GlyphQuad {
        glm::vec2 p0;
        glm::vec2 p1;
        glm::vec2 uv0;
        glm::vec2 uv1;
    };

    /// Computes screen-space textured quads for a string at (x, y) top-left.
    void build_quads(std::string_view text,
                     float x,
                     float y,
                     float scale,
                     std::vector<GlyphQuad>& outQuads) const;

    static glm::vec2 measure(std::string_view text, float scale);

private:
    Texture2D m_atlas;
};
