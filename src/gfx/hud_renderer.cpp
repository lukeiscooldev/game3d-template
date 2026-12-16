#include "gfx/hud_renderer.hpp"
#include "game/player.hpp"
#include "scene/world.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <glm/gtc/matrix_transform.hpp>

namespace {
constexpr float kPi = 3.14159265359f;
constexpr float kTwoPi = 6.28318530718f;
} // namespace

HudRenderer::~HudRenderer() {
    destroy();
}

bool HudRenderer::init(bool isGles) {
    if (!m_shader.load_from_files("shaders/hud_2d.vert", "shaders/hud_2d.frag", isGles)) {
        return false;
    }

    m_whiteTex = Texture2D::make_white();
    m_font.init();

    gl::GenVertexArrays(1, &m_vao);
    gl::GenBuffers(1, &m_vbo);

    gl::BindVertexArray(m_vao);
    gl::BindBuffer(GL_ARRAY_BUFFER, m_vbo);
    gl::BufferData(GL_ARRAY_BUFFER, 8192 * sizeof(HudVertex), nullptr, GL_DYNAMIC_DRAW);

    gl::EnableVertexAttribArray(0);
    gl::VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(HudVertex),
                            reinterpret_cast<const void*>(offsetof(HudVertex, pos)));
    gl::EnableVertexAttribArray(1);
    gl::VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(HudVertex),
                            reinterpret_cast<const void*>(offsetof(HudVertex, uv)));

    gl::BindVertexArray(0);
    return true;
}

void HudRenderer::destroy() {
    if (m_vbo != 0) {
        gl::DeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_vao != 0) {
        gl::DeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    m_font.destroy();
    m_whiteTex.destroy();
    m_shader.destroy();
}

void HudRenderer::begin_2d(int screenWidth, int screenHeight) {
    gl::Disable(GL_DEPTH_TEST);
    gl::Disable(GL_CULL_FACE);
    gl::Enable(GL_BLEND);
    gl::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_shader.use();
    const glm::mat4 ortho = glm::ortho(0.0f,
                                       static_cast<float>(screenWidth),
                                       static_cast<float>(screenHeight),
                                       0.0f,
                                       -1.0f,
                                       1.0f);
    m_shader.set_mat4("uOrtho", ortho);
    m_shader.set_int("uTexture", 0);
    gl::BindVertexArray(m_vao);
}

void HudRenderer::end_2d() {
    gl::BindVertexArray(0);
    gl::Disable(GL_BLEND);
    gl::Enable(GL_CULL_FACE);
    gl::Enable(GL_DEPTH_TEST);
}

void HudRenderer::upload_and_draw(GLenum mode,
                                  const std::vector<HudVertex>& verts,
                                  const Texture2D& tex,
                                  glm::vec4 color) {
    if (verts.empty()) return;
    tex.bind(0);
    m_shader.set_vec4("uColor", color);
    gl::BindBuffer(GL_ARRAY_BUFFER, m_vbo);
    gl::BufferData(GL_ARRAY_BUFFER,
                   static_cast<GLsizeiptr>(verts.size() * sizeof(HudVertex)),
                   verts.data(),
                   GL_DYNAMIC_DRAW);
    gl::DrawArrays(mode, 0, static_cast<GLsizei>(verts.size()));
}

void HudRenderer::draw_solid_circle(glm::vec2 center, float radius, glm::vec4 color, int segments) {
    std::vector<HudVertex> verts;
    verts.reserve(static_cast<size_t>(segments) + 2);
    verts.push_back({center, {0.5f, 0.5f}});
    for (int i = 0; i <= segments; ++i) {
        const float a = (static_cast<float>(i) / segments) * kTwoPi;
        verts.push_back({{center.x + std::cos(a) * radius, center.y + std::sin(a) * radius}, {0.5f, 0.5f}});
    }
    upload_and_draw(GL_TRIANGLE_FAN, verts, m_whiteTex, color);
}

void HudRenderer::draw_ring(glm::vec2 center, float radius, float thickness, glm::vec4 color, int segments) {
    const float rIn = radius - thickness * 0.5f;
    const float rOut = radius + thickness * 0.5f;

    std::vector<HudVertex> verts;
    verts.reserve(static_cast<size_t>(segments) * 6);
    for (int i = 0; i < segments; ++i) {
        const float a0 = (static_cast<float>(i) / segments) * kTwoPi;
        const float a1 = (static_cast<float>(i + 1) / segments) * kTwoPi;
        const glm::vec2 d0(std::cos(a0), std::sin(a0));
        const glm::vec2 d1(std::cos(a1), std::sin(a1));

        const glm::vec2 i0 = center + d0 * rIn;
        const glm::vec2 o0 = center + d0 * rOut;
        const glm::vec2 i1 = center + d1 * rIn;
        const glm::vec2 o1 = center + d1 * rOut;

        verts.push_back({i0, {0.5f, 0.5f}});
        verts.push_back({o0, {0.5f, 0.5f}});
        verts.push_back({o1, {0.5f, 0.5f}});
        verts.push_back({i0, {0.5f, 0.5f}});
        verts.push_back({o1, {0.5f, 0.5f}});
        verts.push_back({i1, {0.5f, 0.5f}});
    }
    upload_and_draw(GL_TRIANGLES, verts, m_whiteTex, color);
}

void HudRenderer::draw_sector(glm::vec2 center, float rIn, float rOut, float a0, float a1, glm::vec4 color, int steps) {
    std::vector<HudVertex> verts;
    verts.reserve(static_cast<size_t>(steps) * 6);
    for (int i = 0; i < steps; ++i) {
        const float t0 = a0 + (a1 - a0) * (static_cast<float>(i) / steps);
        const float t1 = a0 + (a1 - a0) * (static_cast<float>(i + 1) / steps);
        const glm::vec2 d0(std::cos(t0), std::sin(t0));
        const glm::vec2 d1(std::cos(t1), std::sin(t1));

        const glm::vec2 i0 = center + d0 * rIn;
        const glm::vec2 o0 = center + d0 * rOut;
        const glm::vec2 i1 = center + d1 * rIn;
        const glm::vec2 o1 = center + d1 * rOut;

        verts.push_back({i0, {0.5f, 0.5f}});
        verts.push_back({o0, {0.5f, 0.5f}});
        verts.push_back({o1, {0.5f, 0.5f}});
        verts.push_back({i0, {0.5f, 0.5f}});
        verts.push_back({o1, {0.5f, 0.5f}});
        verts.push_back({i1, {0.5f, 0.5f}});
    }
    upload_and_draw(GL_TRIANGLES, verts, m_whiteTex, color);
}

void HudRenderer::draw_rect(glm::vec2 minPt, glm::vec2 maxPt, glm::vec4 color) {
    const std::vector<HudVertex> verts = {
        {{minPt.x, minPt.y}, {0.5f, 0.5f}},
        {{maxPt.x, minPt.y}, {0.5f, 0.5f}},
        {{maxPt.x, maxPt.y}, {0.5f, 0.5f}},
        {{minPt.x, minPt.y}, {0.5f, 0.5f}},
        {{maxPt.x, maxPt.y}, {0.5f, 0.5f}},
        {{minPt.x, maxPt.y}, {0.5f, 0.5f}},
    };
    upload_and_draw(GL_TRIANGLES, verts, m_whiteTex, color);
}

void HudRenderer::draw_rect_outline(glm::vec2 minPt, glm::vec2 maxPt, float t, glm::vec4 color) {
    draw_rect({minPt.x, minPt.y}, {maxPt.x, minPt.y + t}, color);
    draw_rect({minPt.x, maxPt.y - t}, {maxPt.x, maxPt.y}, color);
    draw_rect({minPt.x, minPt.y}, {minPt.x + t, maxPt.y}, color);
    draw_rect({maxPt.x - t, minPt.y}, {maxPt.x, maxPt.y}, color);
}

void HudRenderer::draw_triangles(const std::vector<glm::vec2>& pts, glm::vec4 color) {
    std::vector<HudVertex> verts;
    verts.reserve(pts.size());
    for (const auto& p : pts) {
        verts.push_back({p, {0.5f, 0.5f}});
    }
    upload_and_draw(GL_TRIANGLES, verts, m_whiteTex, color);
}

void HudRenderer::draw_star(glm::vec2 center, float radius, glm::vec4 color) {
    std::vector<HudVertex> verts;
    verts.reserve(12);
    verts.push_back({center, {0.5f, 0.5f}});
    for (int i = 0; i <= 10; ++i) {
        const float r = (i % 2 == 0) ? radius : radius * 0.44f;
        const float a = -kPi * 0.5f + static_cast<float>(i) * (kTwoPi / 10.0f);
        verts.push_back({{center.x + std::cos(a) * r, center.y + std::sin(a) * r}, {0.5f, 0.5f}});
    }
    upload_and_draw(GL_TRIANGLE_FAN, verts, m_whiteTex, color);
}

void HudRenderer::draw_weapon_icon(WeaponId id, glm::vec2 c, float s, glm::vec4 col) {
    switch (id) {
    case WeaponId::Fists:
        draw_rect({c.x - 10 * s, c.y - 7 * s}, {c.x + 10 * s, c.y + 7 * s}, col);
        draw_rect({c.x - 8 * s, c.y + 6 * s}, {c.x + 6 * s, c.y + 12 * s}, col * 0.85f);
        break;
    case WeaponId::Pistol:
        draw_rect({c.x - 12 * s, c.y - 6 * s}, {c.x + 13 * s, c.y + 1 * s}, col);
        draw_rect({c.x - 11 * s, c.y + 1 * s}, {c.x - 4 * s, c.y + 11 * s}, col);
        break;
    case WeaponId::SMG:
        draw_rect({c.x - 14 * s, c.y - 5 * s}, {c.x + 16 * s, c.y + 2 * s}, col);
        draw_rect({c.x - 2 * s, c.y + 2 * s}, {c.x + 3 * s, c.y + 14 * s}, col);
        draw_rect({c.x - 12 * s, c.y + 2 * s}, {c.x - 7 * s, c.y + 10 * s}, col);
        break;
    case WeaponId::Shotgun:
        draw_rect({c.x - 20 * s, c.y - 4 * s}, {c.x + 20 * s, c.y + 1 * s}, col);
        draw_rect({c.x - 22 * s, c.y + 1 * s}, {c.x - 10 * s, c.y + 7 * s}, col);
        draw_rect({c.x + 2 * s, c.y + 1 * s}, {c.x + 13 * s, c.y + 5 * s}, col);
        break;
    case WeaponId::Rifle:
        draw_rect({c.x - 20 * s, c.y - 4 * s}, {c.x + 22 * s, c.y + 1 * s}, col);
        draw_rect({c.x - 22 * s, c.y - 1 * s}, {c.x - 12 * s, c.y + 7 * s}, col);
        draw_rect({c.x + 0 * s, c.y + 1 * s}, {c.x + 5 * s, c.y + 12 * s}, col);
        draw_rect({c.x - 4 * s, c.y - 8 * s}, {c.x + 4 * s, c.y - 4 * s}, col);
        break;
    case WeaponId::RPG:
        draw_rect({c.x - 22 * s, c.y - 4 * s}, {c.x + 16 * s, c.y + 4 * s}, col);
        draw_triangles({
            {c.x + 16 * s, c.y - 5 * s},
            {c.x + 25 * s, c.y},
            {c.x + 16 * s, c.y + 5 * s},
        }, {0.95f, 0.35f, 0.25f, col.a});
        break;
    default:
        break;
    }
}

void HudRenderer::draw_text(std::string_view text, float x, float y, float scale, glm::vec4 color) {
    if (text.empty()) return;
    std::vector<BitmapFont::GlyphQuad> quads;
    m_font.build_quads(text, x, y, scale, quads);
    if (quads.empty()) return;

    std::vector<HudVertex> verts;
    verts.reserve(quads.size() * 6);
    for (const auto& q : quads) {
        verts.push_back({{q.p0.x, q.p0.y}, {q.uv0.x, q.uv0.y}});
        verts.push_back({{q.p1.x, q.p0.y}, {q.uv1.x, q.uv0.y}});
        verts.push_back({{q.p1.x, q.p1.y}, {q.uv1.x, q.uv1.y}});
        verts.push_back({{q.p0.x, q.p0.y}, {q.uv0.x, q.uv0.y}});
        verts.push_back({{q.p1.x, q.p1.y}, {q.uv1.x, q.uv1.y}});
        verts.push_back({{q.p0.x, q.p1.y}, {q.uv0.x, q.uv1.y}});
    }
    upload_and_draw(GL_TRIANGLES, verts, m_font.texture(), color);
}

void HudRenderer::draw_text_shadow(std::string_view text, float x, float y, float scale, glm::vec4 color) {
    draw_text(text, x + scale * 0.8f, y + scale * 0.8f, scale, {0.0f, 0.0f, 0.0f, 0.78f * color.a});
    draw_text(text, x, y, scale, color);
}

void HudRenderer::draw_text_centered(std::string_view text, glm::vec2 center, float scale, glm::vec4 color) {
    const glm::vec2 sz = BitmapFont::measure(text, scale);
    draw_text_shadow(text, center.x - sz.x * 0.5f, center.y - sz.y * 0.5f, scale, color);
}

void HudRenderer::render_gameplay_hud(int screenWidth,
                                      int screenHeight,
                                      const TouchHudState& touchHud,
                                      const Player& player,
                                      const World& world,
                                      bool firstPerson,
                                      float cameraYawDeg,
                                      bool wheelOpen,
                                      int wheelSelectedSlot) {
    begin_2d(screenWidth, screenHeight);

    const float w = static_cast<float>(screenWidth);
    const float h = static_cast<float>(screenHeight);

    // 0. Damage flash border
    if (player.damage_flash_timer() > 0.0f) {
        const float a = std::min(0.45f, player.damage_flash_timer() * 1.2f);
        draw_rect({0, 0}, {w, 26}, {0.95f, 0.12f, 0.12f, a});
        draw_rect({0, h - 26}, {w, h}, {0.95f, 0.12f, 0.12f, a});
        draw_rect({0, 0}, {26, h}, {0.95f, 0.12f, 0.12f, a});
        draw_rect({w - 26, 0}, {w, h}, {0.95f, 0.12f, 0.12f, a});
    }

    // 1. Center Crosshair + Hit-marker
    const glm::vec2 mid(w * 0.5f, h * 0.5f);
    if (!wheelOpen) {
        const float spread = 5.0f + player.weapons().recoilOffset * 48.0f;
        const glm::vec4 chCol = firstPerson ? glm::vec4(1, 1, 1, 0.90f) : glm::vec4(1, 1, 1, 0.72f);
        draw_rect({mid.x - spread - 6.0f, mid.y - 1.5f}, {mid.x - spread, mid.y + 1.5f}, chCol);
        draw_rect({mid.x + spread, mid.y - 1.5f}, {mid.x + spread + 6.0f, mid.y + 1.5f}, chCol);
        draw_rect({mid.x - 1.5f, mid.y - spread - 6.0f}, {mid.x + 1.5f, mid.y - spread}, chCol);
        draw_rect({mid.x - 1.5f, mid.y + spread}, {mid.x + 1.5f, mid.y + spread + 6.0f}, chCol);
        draw_solid_circle(mid, 1.8f, chCol, 12);

        if (player.hit_marker_timer() > 0.0f) {
            const float a = std::min(1.0f, player.hit_marker_timer() * 6.0f);
            const glm::vec4 hmCol(1.0f, 0.25f, 0.22f, a);
            draw_triangles({
                {mid.x - 11, mid.y - 13}, {mid.x - 13, mid.y - 11}, {mid.x - 4, mid.y - 4},
                {mid.x + 11, mid.y - 13}, {mid.x + 4, mid.y - 4}, {mid.x + 13, mid.y - 11},
                {mid.x - 11, mid.y + 13}, {mid.x - 4, mid.y + 4}, {mid.x - 13, mid.y + 11},
                {mid.x + 11, mid.y + 13}, {mid.x + 13, mid.y + 11}, {mid.x + 4, mid.y + 4},
            }, hmCol);
        }
    }

    // 2. Top-Left GTA Circular Radar Minimap
    {
        const glm::vec2 rc(86.0f, 86.0f);
        const float rad = 64.0f;
        const float mapRange = 52.0f;
        const float scalePx = rad / mapRange;
        const float rotRad = glm::radians(-(cameraYawDeg + 90.0f));
        const float cs = std::cos(rotRad);
        const float sn = std::sin(rotRad);

        auto world_to_radar = [&](glm::vec3 wp, glm::vec2& out) -> bool {
            const float dx = wp.x - player.position().x;
            const float dz = wp.z - player.position().z;
            const float rx = dx * cs - dz * sn;
            const float ry = dx * sn + dz * cs;
            glm::vec2 pt(rx * scalePx, ry * scalePx);
            const float len = std::hypot(pt.x, pt.y);
            if (len > rad - 5.0f) {
                return false;
            }
            out = rc + pt;
            return true;
        };

        draw_solid_circle(rc, rad + 3.0f, {0.04f, 0.06f, 0.09f, 0.85f}, 40);
        draw_solid_circle(rc, rad, {0.09f, 0.14f, 0.19f, 0.78f}, 40);
        draw_ring(rc, rad * 0.5f, 1.0f, {1.0f, 1.0f, 1.0f, 0.12f}, 32);

        // Nearby building/platform dots
        for (const Entity& e : world.entities()) {
            if (!e.solid || !e.active) continue;
            glm::vec2 rp;
            if (world_to_radar(e.position, rp)) {
                const float s = std::clamp(std::max(e.scale.x, e.scale.z) * scalePx * 0.4f, 2.0f, 8.0f);
                draw_rect({rp.x - s, rp.y - s}, {rp.x + s, rp.y + s}, {0.52f, 0.58f, 0.66f, 0.55f});
            }
        }

        // Explosive barrel orange blips
        for (const RigidProp& pr : world.rigid_props()) {
            if (!pr.active || !pr.explosive) continue;
            glm::vec2 rp;
            if (world_to_radar(pr.position, rp)) {
                draw_solid_circle(rp, 2.8f, {0.98f, 0.55f, 0.15f, 0.90f}, 10);
            }
        }

        // Pickups (green/cyan blips)
        for (const Pickup& pk : world.pickups()) {
            if (!pk.active) continue;
            glm::vec2 rp;
            if (world_to_radar(pk.position, rp)) {
                const glm::vec4 col = (pk.kind == PickupKind::Health)
                    ? glm::vec4(0.95f, 0.35f, 0.35f, 0.95f)
                    : glm::vec4(0.30f, 0.95f, 0.55f, 0.95f);
                draw_solid_circle(rp, 3.2f, col, 10);
            }
        }

        // Target / Rival red blips
        for (const TargetActor& t : world.targets()) {
            if (!t.alive) continue;
            glm::vec2 rp;
            if (world_to_radar(t.position, rp)) {
                draw_solid_circle(rp, 3.6f, {0.98f, 0.22f, 0.22f, 0.98f}, 12);
            }
        }

        // North marker on ring
        const glm::vec2 northDir(sn, -cs);
        const glm::vec2 northPos = rc + northDir * (rad - 2.0f);
        draw_solid_circle(northPos, 7.5f, {0.06f, 0.08f, 0.12f, 0.95f}, 16);
        draw_text_centered("N", northPos, 1.3f, {0.98f, 0.85f, 0.30f, 1.0f});

        // Player center arrow
        draw_triangles({
            {rc.x, rc.y - 7.5f},
            {rc.x - 5.5f, rc.y + 5.5f},
            {rc.x + 5.5f, rc.y + 5.5f},
        }, {1.0f, 1.0f, 1.0f, 0.98f});

        draw_ring(rc, rad + 1.5f, 2.5f, {0.78f, 0.86f, 0.95f, 0.72f}, 40);

        // Top-left MENU button beside Radar
        draw_rect(touchHud.menuBtnMin, touchHud.menuBtnMax, {0.07f, 0.10f, 0.14f, 0.75f});
        draw_rect_outline(touchHud.menuBtnMin, touchHud.menuBtnMax, 1.5f, {0.65f, 0.78f, 0.92f, 0.65f});
        draw_text_centered("MENU", (touchHud.menuBtnMin + touchHud.menuBtnMax) * 0.5f, 2.0f, {1, 1, 1, 0.95f});

        // Map name + crystal count under radar
        const char* mapLabel = (world.current_map() == MapId::TestArena) ? "TEST ARENA" : "DOWNTOWN";
        char crystalBuf[32];
        std::snprintf(crystalBuf, sizeof(crystalBuf), "%s %d/%d",
                      mapLabel, world.collected_crystals(), world.total_crystals());
        draw_text_shadow(crystalBuf, 20.0f, 160.0f, 1.7f, {0.88f, 0.94f, 1.0f, 0.92f});
    }

    // 3. Top-Right GTA Status Corner (Weapon Card, Health, Armor, Cash, Wanted Stars)
    {
        const auto& inv = player.weapons();
        const auto& spec = inv.current_spec();
        const auto& slot = inv.current_slot();

        // Weapon card
        draw_rect(touchHud.weaponCardMin, touchHud.weaponCardMax, {0.06f, 0.08f, 0.12f, 0.78f});
        draw_rect_outline(touchHud.weaponCardMin, touchHud.weaponCardMax, 2.0f, {spec.accentColor.r, spec.accentColor.g, spec.accentColor.b, 0.85f});
        draw_weapon_icon(spec.id, {touchHud.weaponCardMin.x + 48.0f, touchHud.weaponCardMin.y + 33.0f}, 1.35f, {1, 1, 1, 0.95f});
        draw_text_shadow(spec.name, touchHud.weaponCardMin.x + 92.0f, touchHud.weaponCardMin.y + 13.0f, 2.0f, {1, 1, 1, 0.98f});

        char ammoBuf[32];
        if (spec.melee) {
            std::snprintf(ammoBuf, sizeof(ammoBuf), "MELEE");
        } else if (inv.reloading) {
            std::snprintf(ammoBuf, sizeof(ammoBuf), "RELOAD...");
        } else {
            std::snprintf(ammoBuf, sizeof(ammoBuf), "%d / %d", slot.magAmmo, slot.reserveAmmo);
        }
        draw_text_shadow(ammoBuf, touchHud.weaponCardMin.x + 92.0f, touchHud.weaponCardMin.y + 39.0f, 2.0f,
                         {spec.accentColor.r, spec.accentColor.g, spec.accentColor.b, 0.98f});

        // Health & Armor bars
        const float barLeft = w - 230.0f;
        const float barRight = w - 16.0f;
        const float barW = barRight - barLeft;

        // Health
        const float hpRatio = std::clamp(player.health() / player.max_health(), 0.0f, 1.0f);
        draw_rect({barLeft, 90.0f}, {barRight, 108.0f}, {0.06f, 0.08f, 0.12f, 0.78f});
        draw_rect({barLeft + 2.0f, 92.0f}, {barLeft + 2.0f + (barW - 4.0f) * hpRatio, 106.0f},
                  {0.26f, 0.82f, 0.36f, 0.96f});
        char hpBuf[16];
        std::snprintf(hpBuf, sizeof(hpBuf), "HP %d", static_cast<int>(std::ceil(player.health())));
        draw_text_shadow(hpBuf, barLeft + 6.0f, 93.0f, 1.6f, {1, 1, 1, 0.95f});

        // Armor
        const float apRatio = std::clamp(player.armor() / player.max_armor(), 0.0f, 1.0f);
        draw_rect({barLeft, 113.0f}, {barRight, 129.0f}, {0.06f, 0.08f, 0.12f, 0.78f});
        draw_rect({barLeft + 2.0f, 115.0f}, {barLeft + 2.0f + (barW - 4.0f) * apRatio, 127.0f},
                  {0.22f, 0.74f, 0.96f, 0.96f});
        char apBuf[16];
        std::snprintf(apBuf, sizeof(apBuf), "AP %d", static_cast<int>(std::ceil(player.armor())));
        draw_text_shadow(apBuf, barLeft + 6.0f, 115.0f, 1.5f, {1, 1, 1, 0.95f});

        // Cash counter ($000250)
        char cashBuf[24];
        std::snprintf(cashBuf, sizeof(cashBuf), "$%06d", player.cash());
        const glm::vec2 cashSz = BitmapFont::measure(cashBuf, 2.8f);
        draw_text_shadow(cashBuf, barRight - cashSz.x, 136.0f, 2.8f, {0.32f, 0.92f, 0.42f, 1.0f});

        // Wanted stars (1..5)
        for (int i = 0; i < 5; ++i) {
            const float sx = barRight - 14.0f - static_cast<float>(4 - i) * 28.0f;
            const float sy = 174.0f;
            const bool active = i < player.wanted_stars();
            draw_star({sx, sy}, 11.0f,
                      active ? glm::vec4(0.98f, 0.80f, 0.22f, 1.0f)
                             : glm::vec4(0.20f, 0.24f, 0.30f, 0.55f));
        }
    }

    // 4. GTA Weapon Wheel Overlay
    if (wheelOpen) {
        draw_rect({0, 0}, {w, h}, {0.03f, 0.05f, 0.08f, 0.48f});
        const float rIn = 62.0f;
        const float rOut = 178.0f;
        draw_solid_circle(mid, rIn - 4.0f, {0.06f, 0.09f, 0.14f, 0.88f}, 36);

        const float sliceSpan = kTwoPi / static_cast<float>(kWeaponCount);
        for (int i = 0; i < kWeaponCount; ++i) {
            const float aMid = -kPi * 0.5f + static_cast<float>(i) * sliceSpan;
            const float a0 = aMid - sliceSpan * 0.48f;
            const float a1 = aMid + sliceSpan * 0.48f;
            const bool sel = (i == wheelSelectedSlot);
            const auto& sp = get_weapon_spec(static_cast<WeaponId>(i));

            const glm::vec4 secCol = sel
                ? glm::vec4(sp.accentColor.r, sp.accentColor.g, sp.accentColor.b, 0.72f)
                : glm::vec4(0.08f, 0.12f, 0.18f, 0.78f);
            draw_sector(mid, rIn, rOut, a0, a1, secCol, 16);

            const glm::vec2 iconPos = mid + glm::vec2(std::cos(aMid), std::sin(aMid)) * ((rIn + rOut) * 0.5f);
            draw_weapon_icon(sp.id, iconPos + glm::vec2(0, -10.0f), 1.15f, {1, 1, 1, 0.96f});
            draw_text_centered(sp.name, iconPos + glm::vec2(0, 14.0f), 1.45f, {1, 1, 1, 0.96f});
        }

        const auto& selSpec = get_weapon_spec(static_cast<WeaponId>(std::clamp(wheelSelectedSlot, 0, kWeaponCount - 1)));
        draw_text_centered(selSpec.name, mid + glm::vec2(0, -8.0f), 2.1f, {1, 1, 1, 1.0f});
        draw_text_centered(selSpec.shortTag, mid + glm::vec2(0, 14.0f), 1.6f,
                           {selSpec.accentColor.r, selSpec.accentColor.g, selSpec.accentColor.b, 1.0f});
    }

    // 5. Touch HUD Controls
    if (touchHud.visible && !wheelOpen) {
        const auto& joy = touchHud.joystick;
        draw_solid_circle(joy.activeCenter, joy.outerRadius,
                          {0.08f, 0.12f, 0.18f, joy.active ? 0.46f : 0.28f});
        draw_ring(joy.activeCenter, joy.outerRadius, 2.5f,
                  {1.0f, 1.0f, 1.0f, joy.active ? 0.75f : 0.42f});
        draw_solid_circle(joy.knobPos, joy.knobRadius,
                          {0.32f, 0.84f, 1.0f, joy.active ? 0.90f : 0.58f});

        auto draw_btn = [&](const TouchButtonLayout& b, glm::vec4 accent, const char* label) {
            draw_solid_circle(b.center, b.radius,
                              b.pressed ? glm::vec4(accent.r, accent.g, accent.b, 0.78f)
                                        : glm::vec4(0.08f, 0.12f, 0.18f, 0.50f));
            draw_ring(b.center, b.radius, 2.5f, accent);
            draw_text_centered(label, b.center, 1.7f, {1.0f, 1.0f, 1.0f, 0.95f});
        };

        draw_btn(touchHud.fireButton, {0.98f, 0.35f, 0.28f, 0.90f}, "FIRE");
        draw_btn(touchHud.jumpButton, {0.36f, 0.92f, 0.52f, 0.88f}, "JUMP");
        draw_btn(touchHud.reloadButton, {0.35f, 0.78f, 0.98f, 0.88f}, "REL");
        draw_btn(touchHud.sprintButton, {0.98f, 0.70f, 0.25f, 0.88f}, "RUN");
        draw_btn(touchHud.camButton,
                 firstPerson ? glm::vec4(0.30f, 0.88f, 0.98f, 0.90f)
                             : glm::vec4(0.98f, 0.72f, 0.25f, 0.90f),
                 firstPerson ? "1P" : "3P");
        draw_btn(touchHud.wheelButton, {0.82f, 0.58f, 0.98f, 0.88f}, "WEAP");
    }

    end_2d();
}

void HudRenderer::render_menu(int screenWidth,
                              int screenHeight,
                              const std::string& title,
                              const std::string& subtitle,
                              const std::vector<MenuButtonItem>& buttons,
                              const std::string& footerHint) {
    begin_2d(screenWidth, screenHeight);

    const float w = static_cast<float>(screenWidth);
    const float h = static_cast<float>(screenHeight);

    // Subtle dark gradient backdrop over the live 3D orbiting map
    draw_rect({0, 0}, {w, h}, {0.03f, 0.05f, 0.09f, 0.54f});

    // Panel framing
    float panelMinX = w * 0.5f - 220.0f;
    float panelMaxX = w * 0.5f + 220.0f;
    float panelMinY = 64.0f;
    float panelMaxY = h - 48.0f;
    if (!buttons.empty()) {
        panelMinX = buttons.front().minPt.x - 28.0f;
        panelMaxX = buttons.front().maxPt.x + 28.0f;
        panelMinY = buttons.front().minPt.y - 96.0f;
        panelMaxY = buttons.back().maxPt.y + 48.0f;
    }

    draw_rect({panelMinX, panelMinY}, {panelMaxX, panelMaxY}, {0.06f, 0.09f, 0.14f, 0.86f});
    draw_rect_outline({panelMinX, panelMinY}, {panelMaxX, panelMaxY}, 2.0f, {0.32f, 0.82f, 0.98f, 0.72f});

    const float centerX = (panelMinX + panelMaxX) * 0.5f;
    draw_text_centered(title, {centerX, panelMinY + 34.0f}, 3.6f, {0.98f, 0.82f, 0.28f, 1.0f});
    draw_text_centered(subtitle, {centerX, panelMinY + 66.0f}, 1.8f, {0.76f, 0.86f, 0.96f, 0.92f});

    for (const auto& btn : buttons) {
        const glm::vec4 bg = btn.hovered
            ? (btn.accent ? glm::vec4(0.18f, 0.58f, 0.34f, 0.95f) : glm::vec4(0.18f, 0.34f, 0.52f, 0.92f))
            : (btn.accent ? glm::vec4(0.12f, 0.42f, 0.24f, 0.88f) : glm::vec4(0.10f, 0.14f, 0.21f, 0.88f));
        const glm::vec4 border = btn.hovered
            ? glm::vec4(0.98f, 0.84f, 0.32f, 0.98f)
            : (btn.accent ? glm::vec4(0.36f, 0.92f, 0.52f, 0.85f) : glm::vec4(0.45f, 0.62f, 0.82f, 0.65f));

        draw_rect(btn.minPt, btn.maxPt, bg);
        draw_rect_outline(btn.minPt, btn.maxPt, 2.0f, border);
        draw_text_centered(btn.label, (btn.minPt + btn.maxPt) * 0.5f, 2.2f, {1.0f, 1.0f, 1.0f, 0.98f});
    }

    if (!footerHint.empty()) {
        draw_text_centered(footerHint, {centerX, panelMaxY - 20.0f}, 1.45f, {0.72f, 0.78f, 0.86f, 0.88f});
    }

    end_2d();
}
