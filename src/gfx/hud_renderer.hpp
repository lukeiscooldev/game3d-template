#pragma once

#include "core/gl_api.hpp"
#include "core/input.hpp"
#include "gfx/shader.hpp"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <vector>

/// Immediate-style 2D overlay renderer for crosshair, touch controls, and status bars.
class HudRenderer {
public:
    HudRenderer() = default;
    ~HudRenderer();

    HudRenderer(const HudRenderer&) = delete;
    HudRenderer& operator=(const HudRenderer&) = delete;

    bool init(bool isGles);
    void destroy();

    void render(int screenWidth,
                int screenHeight,
                const TouchHudState& touchHud,
                bool firstPerson,
                int collectedCount,
                int totalCollectibles);

private:
    void draw_solid_circle(glm::vec2 center, float radius, glm::vec4 color, int segments = 32);
    void draw_ring(glm::vec2 center, float radius, float thickness, glm::vec4 color, int segments = 32);
    void draw_rect(glm::vec2 minPt, glm::vec2 maxPt, glm::vec4 color);
    void draw_triangles(const std::vector<glm::vec2>& pts, glm::vec4 color);
    void upload_and_draw(GLenum mode, const std::vector<glm::vec2>& pts, glm::vec4 color);

    Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
};
