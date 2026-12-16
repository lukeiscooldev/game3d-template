#include "gfx/hud_renderer.hpp"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {
constexpr float kTwoPi = 6.28318530718f;
}

HudRenderer::~HudRenderer() {
    destroy();
}

bool HudRenderer::init(bool isGles) {
    if (!m_shader.load_from_files("shaders/hud_2d.vert", "shaders/hud_2d.frag", isGles)) {
        return false;
    }

    gl::GenVertexArrays(1, &m_vao);
    gl::GenBuffers(1, &m_vbo);

    gl::BindVertexArray(m_vao);
    gl::BindBuffer(GL_ARRAY_BUFFER, m_vbo);
    gl::BufferData(GL_ARRAY_BUFFER, 4096 * sizeof(glm::vec2), nullptr, GL_DYNAMIC_DRAW);
    gl::EnableVertexAttribArray(0);
    gl::VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);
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
    m_shader.destroy();
}

void HudRenderer::upload_and_draw(GLenum mode, const std::vector<glm::vec2>& pts, glm::vec4 color) {
    if (pts.empty()) return;
    m_shader.set_vec4("uColor", color);
    gl::BindBuffer(GL_ARRAY_BUFFER, m_vbo);
    gl::BufferData(GL_ARRAY_BUFFER,
                   static_cast<GLsizeiptr>(pts.size() * sizeof(glm::vec2)),
                   pts.data(),
                   GL_DYNAMIC_DRAW);
    gl::DrawArrays(mode, 0, static_cast<GLsizei>(pts.size()));
}

void HudRenderer::draw_solid_circle(glm::vec2 center, float radius, glm::vec4 color, int segments) {
    std::vector<glm::vec2> pts;
    pts.reserve(static_cast<size_t>(segments) + 2);
    pts.push_back(center);
    for (int i = 0; i <= segments; ++i) {
        const float a = (static_cast<float>(i) / static_cast<float>(segments)) * kTwoPi;
        pts.emplace_back(center.x + std::cos(a) * radius, center.y + std::sin(a) * radius);
    }
    upload_and_draw(GL_TRIANGLE_FAN, pts, color);
}

void HudRenderer::draw_ring(glm::vec2 center, float radius, float thickness, glm::vec4 color, int segments) {
    const float rIn = radius - thickness * 0.5f;
    const float rOut = radius + thickness * 0.5f;

    std::vector<glm::vec2> pts;
    pts.reserve(static_cast<size_t>(segments) * 6);
    for (int i = 0; i < segments; ++i) {
        const float a0 = (static_cast<float>(i) / static_cast<float>(segments)) * kTwoPi;
        const float a1 = (static_cast<float>(i + 1) / static_cast<float>(segments)) * kTwoPi;
        const glm::vec2 d0(std::cos(a0), std::sin(a0));
        const glm::vec2 d1(std::cos(a1), std::sin(a1));

        const glm::vec2 i0 = center + d0 * rIn;
        const glm::vec2 o0 = center + d0 * rOut;
        const glm::vec2 i1 = center + d1 * rIn;
        const glm::vec2 o1 = center + d1 * rOut;

        pts.push_back(i0);
        pts.push_back(o0);
        pts.push_back(o1);
        pts.push_back(i0);
        pts.push_back(o1);
        pts.push_back(i1);
    }
    upload_and_draw(GL_TRIANGLES, pts, color);
}

void HudRenderer::draw_rect(glm::vec2 minPt, glm::vec2 maxPt, glm::vec4 color) {
    const std::vector<glm::vec2> pts = {
        {minPt.x, minPt.y},
        {maxPt.x, minPt.y},
        {maxPt.x, maxPt.y},
        {minPt.x, minPt.y},
        {maxPt.x, maxPt.y},
        {minPt.x, maxPt.y},
    };
    upload_and_draw(GL_TRIANGLES, pts, color);
}

void HudRenderer::draw_triangles(const std::vector<glm::vec2>& pts, glm::vec4 color) {
    upload_and_draw(GL_TRIANGLES, pts, color);
}

void HudRenderer::render(int screenWidth,
                         int screenHeight,
                         const TouchHudState& touchHud,
                         bool firstPerson,
                         int collectedCount,
                         int totalCollectibles) {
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
    gl::BindVertexArray(m_vao);

    // 1. Center crosshair in 1st-person mode (subtle dot in 3rd-person)
    const glm::vec2 mid(screenWidth * 0.5f, screenHeight * 0.5f);
    if (firstPerson) {
        const glm::vec4 chColor(1.0f, 1.0f, 1.0f, 0.85f);
        draw_rect({mid.x - 10.0f, mid.y - 1.5f}, {mid.x - 3.0f, mid.y + 1.5f}, chColor);
        draw_rect({mid.x + 3.0f,  mid.y - 1.5f}, {mid.x + 10.0f, mid.y + 1.5f}, chColor);
        draw_rect({mid.x - 1.5f, mid.y - 10.0f}, {mid.x + 1.5f, mid.y - 3.0f}, chColor);
        draw_rect({mid.x - 1.5f, mid.y + 3.0f},  {mid.x + 1.5f, mid.y + 10.0f}, chColor);
    } else {
        draw_solid_circle(mid, 3.0f, {1.0f, 1.0f, 1.0f, 0.45f}, 16);
    }

    // 2. Top-left camera mode badge + crystal progress bar
    {
        const glm::vec4 badgeBg(0.08f, 0.10f, 0.14f, 0.60f);
        draw_rect({16.0f, 16.0f}, {196.0f, 52.0f}, badgeBg);
        const glm::vec4 modeAccent = firstPerson
            ? glm::vec4(0.25f, 0.85f, 0.95f, 0.95f)
            : glm::vec4(0.98f, 0.72f, 0.25f, 0.95f);
        draw_rect({22.0f, 22.0f}, {42.0f, 46.0f}, modeAccent);

        // Progress bar for collected crystals
        const float ratio = totalCollectibles > 0
            ? static_cast<float>(collectedCount) / static_cast<float>(totalCollectibles)
            : 0.0f;
        draw_rect({52.0f, 28.0f}, {184.0f, 40.0f}, {1.0f, 1.0f, 1.0f, 0.18f});
        if (ratio > 0.0f) {
            draw_rect({52.0f, 28.0f}, {52.0f + 132.0f * ratio, 40.0f}, {0.35f, 0.95f, 0.55f, 0.95f});
        }
    }

    // 3. On-screen Touch Controls (Virtual Joystick + JUMP / SPRINT / CAM buttons)
    if (touchHud.visible) {
        const auto& joy = touchHud.joystick;
        const glm::vec4 joyFill(0.10f, 0.14f, 0.20f, joy.active ? 0.42f : 0.28f);
        const glm::vec4 joyRing(1.0f, 1.0f, 1.0f, joy.active ? 0.72f : 0.40f);
        const glm::vec4 knobCol(0.35f, 0.85f, 1.0f, joy.active ? 0.88f : 0.55f);

        draw_solid_circle(joy.activeCenter, joy.outerRadius, joyFill);
        draw_ring(joy.activeCenter, joy.outerRadius, 2.5f, joyRing);
        draw_solid_circle(joy.knobPos, joy.knobRadius, knobCol);

        // JUMP button + upward arrow icon
        const auto& jump = touchHud.jumpButton;
        draw_solid_circle(jump.center, jump.radius,
                          jump.pressed ? glm::vec4(0.25f, 0.90f, 0.55f, 0.75f)
                                       : glm::vec4(0.10f, 0.14f, 0.20f, 0.45f));
        draw_ring(jump.center, jump.radius, 2.5f, {0.45f, 0.95f, 0.65f, 0.85f});
        {
            const float r = jump.radius * 0.38f;
            const glm::vec2 c = jump.center;
            draw_triangles({
                {c.x, c.y - r},
                {c.x - r * 0.85f, c.y + r * 0.15f},
                {c.x + r * 0.85f, c.y + r * 0.15f},
            }, {1.0f, 1.0f, 1.0f, 0.90f});
            draw_rect({c.x - r * 0.28f, c.y + r * 0.10f},
                      {c.x + r * 0.28f, c.y + r * 0.85f},
                      {1.0f, 1.0f, 1.0f, 0.90f});
        }

        // SPRINT button + double chevron (>>) icon
        const auto& sprint = touchHud.sprintButton;
        draw_solid_circle(sprint.center, sprint.radius,
                          sprint.pressed ? glm::vec4(0.95f, 0.65f, 0.20f, 0.75f)
                                         : glm::vec4(0.10f, 0.14f, 0.20f, 0.45f));
        draw_ring(sprint.center, sprint.radius, 2.5f, {0.98f, 0.75f, 0.30f, 0.85f});
        {
            const float r = sprint.radius * 0.34f;
            const glm::vec2 c = sprint.center;
            draw_triangles({
                {c.x - r * 0.8f, c.y - r * 0.7f},
                {c.x - r * 0.1f, c.y},
                {c.x - r * 0.8f, c.y + r * 0.7f},
                {c.x + r * 0.05f, c.y - r * 0.7f},
                {c.x + r * 0.75f, c.y},
                {c.x + r * 0.05f, c.y + r * 0.7f},
            }, {1.0f, 1.0f, 1.0f, 0.90f});
        }

        // CAM toggle button (1st/3rd person) + camera icon
        const auto& cam = touchHud.camButton;
        const glm::vec4 camAccent = firstPerson
            ? glm::vec4(0.30f, 0.85f, 0.98f, 0.85f)
            : glm::vec4(0.98f, 0.72f, 0.25f, 0.85f);
        draw_solid_circle(cam.center, cam.radius,
                          cam.pressed ? camAccent : glm::vec4(0.10f, 0.14f, 0.20f, 0.45f));
        draw_ring(cam.center, cam.radius, 2.5f, camAccent);
        {
            const float r = cam.radius * 0.42f;
            const glm::vec2 c = cam.center;
            // Camera body + lens dot
            draw_rect({c.x - r * 0.85f, c.y - r * 0.50f},
                      {c.x + r * 0.55f, c.y + r * 0.50f},
                      {1.0f, 1.0f, 1.0f, 0.90f});
            draw_triangles({
                {c.x + r * 0.50f, c.y},
                {c.x + r * 0.95f, c.y - r * 0.42f},
                {c.x + r * 0.95f, c.y + r * 0.42f},
            }, {1.0f, 1.0f, 1.0f, 0.90f});
        }
    }

    gl::BindVertexArray(0);
    gl::Disable(GL_BLEND);
    gl::Enable(GL_CULL_FACE);
    gl::Enable(GL_DEPTH_TEST);
}
