#pragma once

#include "core/gl_api.hpp"
#include "core/input.hpp"
#include "game/weapons.hpp"
#include "gfx/bitmap_font.hpp"
#include "gfx/shader.hpp"
#include "gfx/texture.hpp"
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <string>
#include <vector>

class Player;
class World;

struct MenuButtonItem {
    std::string label;
    glm::vec2 minPt{0.0f};
    glm::vec2 maxPt{0.0f};
    bool hovered = false;
    bool accent = false;
};

/// 2D overlay renderer for Menus, GTA HUD (radar minimap, weapon card,
/// health/armor/cash/wanted stars, weapon wheel), crosshair, and touch controls.
class HudRenderer {
public:
    HudRenderer() = default;
    ~HudRenderer();

    HudRenderer(const HudRenderer&) = delete;
    HudRenderer& operator=(const HudRenderer&) = delete;

    bool init(bool isGles);
    void destroy();

    void render_gameplay_hud(int screenWidth,
                             int screenHeight,
                             const TouchHudState& touchHud,
                             const Player& player,
                             const World& world,
                             bool firstPerson,
                             float cameraYawDeg,
                             bool wheelOpen,
                             int wheelSelectedSlot);

    void render_menu(int screenWidth,
                     int screenHeight,
                     const std::string& title,
                     const std::string& subtitle,
                     const std::vector<MenuButtonItem>& buttons,
                     const std::string& footerHint);

private:
    struct HudVertex {
        glm::vec2 pos;
        glm::vec2 uv;
    };

    void begin_2d(int screenWidth, int screenHeight);
    void end_2d();

    void draw_solid_circle(glm::vec2 center, float radius, glm::vec4 color, int segments = 32);
    void draw_ring(glm::vec2 center, float radius, float thickness, glm::vec4 color, int segments = 32);
    void draw_sector(glm::vec2 center, float rIn, float rOut, float a0, float a1, glm::vec4 color, int steps = 14);
    void draw_rect(glm::vec2 minPt, glm::vec2 maxPt, glm::vec4 color);
    void draw_rect_outline(glm::vec2 minPt, glm::vec2 maxPt, float thickness, glm::vec4 color);
    void draw_triangles(const std::vector<glm::vec2>& pts, glm::vec4 color);
    void draw_star(glm::vec2 center, float radius, glm::vec4 color);
    void draw_weapon_icon(WeaponId id, glm::vec2 center, float scale, glm::vec4 color);

    void draw_text(std::string_view text, float x, float y, float scale, glm::vec4 color);
    void draw_text_shadow(std::string_view text, float x, float y, float scale, glm::vec4 color);
    void draw_text_centered(std::string_view text, glm::vec2 center, float scale, glm::vec4 color);

    void upload_and_draw(GLenum mode, const std::vector<HudVertex>& verts, const Texture2D& tex, glm::vec4 color);

    Shader m_shader;
    Texture2D m_whiteTex;
    BitmapFont m_font;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
};
