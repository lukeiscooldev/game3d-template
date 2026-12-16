#include "game/player.hpp"
#include "core/input.hpp"
#include "gfx/mesh.hpp"
#include "gfx/shader.hpp"
#include "gfx/texture.hpp"
#include "scene/camera.hpp"
#include "scene/physics.hpp"
#include "scene/world.hpp"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace {

float lerp_angle_deg(float current, float target, float t) {
    float diff = std::fmod(target - current + 540.0f, 360.0f) - 180.0f;
    return current + diff * t;
}

} // namespace

void Player::init(const glm::vec3& spawnPos) {
    m_spawnPos = spawnPos;
    reset();
}

void Player::reset() {
    m_position = m_spawnPos;
    m_velocity = glm::vec3(0.0f);
    m_bodyYawDeg = 0.0f;
    m_walkPhase = 0.0f;
    m_moveSpeedRatio = 0.0f;
    m_grounded = false;
}

glm::vec3 Player::eye_position() const {
    return m_position + glm::vec3(0.0f, 0.68f, 0.0f);
}

void Player::handle_look(const InputManager& input, Camera& camera) {
    const glm::vec2 delta = input.look_delta();
    if (delta.x != 0.0f || delta.y != 0.0f) {
        constexpr float kSensitivity = 0.16f;
        camera.add_rotation(delta.x * kSensitivity, -delta.y * kSensitivity);
    }
}

void Player::fixed_update(const InputManager& input, Camera& camera, World& world, float dt) {
    const glm::vec2 axis = input.move_axis();
    const glm::vec3 fwd = camera.forward_xz();
    const glm::vec3 right = camera.right_xz();

    glm::vec3 wishDir = right * axis.x + fwd * axis.y;
    const float wishLen = glm::length(wishDir);
    if (wishLen > 0.001f) {
        wishDir /= wishLen;
    } else {
        wishDir = glm::vec3(0.0f);
    }

    const float maxSpeed = input.sprint_held() ? 10.5f : 6.4f;
    const glm::vec3 targetVelXZ = wishDir * (std::min(wishLen, 1.0f) * maxSpeed);

    const float accel = m_grounded ? 16.0f : 6.0f;
    const float blend = 1.0f - std::exp(-accel * dt);
    m_velocity.x += (targetVelXZ.x - m_velocity.x) * blend;
    m_velocity.z += (targetVelXZ.z - m_velocity.z) * blend;

    // Jump
    if (m_grounded && input.jump_pressed()) {
        m_velocity.y = 9.0f;
        m_grounded = false;
    }

    // Gravity
    m_velocity.y -= 22.0f * dt;

    const CollisionResult res = resolve_aabb_movement(
        m_position, m_halfExtents, m_velocity, dt, world.solid_colliders());
    m_position = res.position;
    m_velocity = res.velocity;
    m_grounded = res.grounded;

    // Respawn safety if player somehow falls out of bounds
    if (m_position.y < -15.0f) {
        reset();
    }

    // Update character facing & limb walk animation
    const float horizSpeed = glm::length(glm::vec2(m_velocity.x, m_velocity.z));
    m_moveSpeedRatio = std::clamp(horizSpeed / 6.4f, 0.0f, 1.4f);
    if (horizSpeed > 0.35f) {
        const float targetYaw = glm::degrees(std::atan2(m_velocity.x, m_velocity.z));
        m_bodyYawDeg = lerp_angle_deg(m_bodyYawDeg, targetYaw, 1.0f - std::exp(-12.0f * dt));
        m_walkPhase += horizSpeed * dt * 2.2f;
    } else {
        m_walkPhase = 0.0f;
    }

    // Interact with collectibles & bounce pads
    const AABB playerBox = AABB::from_center_extents(m_position, m_halfExtents);
    const AABB feetProbe = AABB::from_center_extents(
        m_position - glm::vec3(0.0f, m_halfExtents.y + 0.06f, 0.0f),
        {m_halfExtents.x * 0.9f, 0.10f, m_halfExtents.z * 0.9f});

    for (Entity& e : world.entities()) {
        if (!e.active) continue;

        if (e.kind == EntityKind::Collectible) {
            const AABB crystalBox = AABB::from_center_extents(e.position, glm::vec3(0.55f));
            if (playerBox.intersects(crystalBox)) {
                e.active = false;
                world.increment_collected();
            }
        } else if (e.kind == EntityKind::BouncePad) {
            const AABB padBox = AABB::from_center_extents(e.position, e.scale * 0.5f);
            if (feetProbe.intersects(padBox) && m_velocity.y <= 0.1f) {
                m_velocity.y = 14.5f;
                m_grounded = false;
            }
        }
    }
}

void Player::render_third_person(Shader& shader, const World& world) const {
    const Mesh& box = world.box_mesh();
    world.white_tex().bind(0);
    shader.set_int("uTexture", 0);
    shader.set_vec2("uTexScale", {1.0f, 1.0f});

    glm::mat4 base(1.0f);
    // Feet sit at m_position.y - m_halfExtents.y
    const glm::vec3 feetPos = m_position - glm::vec3(0.0f, m_halfExtents.y, 0.0f);
    base = glm::translate(base, feetPos);
    base = glm::rotate(base, glm::radians(m_bodyYawDeg), glm::vec3(0.0f, 1.0f, 0.0f));

    auto draw_part = [&](const glm::mat4& local, const glm::vec3& size, const glm::vec3& color) {
        glm::mat4 m = glm::scale(local, size);
        shader.set_mat4("uModel", m);
        shader.set_vec3("uColor", color);
        box.draw();
    };

    const float swing = m_grounded
        ? std::sin(m_walkPhase) * 32.0f * std::min(m_moveSpeedRatio, 1.0f)
        : 22.0f;

    // Torso
    {
        glm::mat4 m = glm::translate(base, {0.0f, 0.98f, 0.0f});
        draw_part(m, {0.52f, 0.68f, 0.28f}, {0.20f, 0.58f, 0.92f});
    }

    // Head + Visor (indicates forward direction)
    {
        glm::mat4 m = glm::translate(base, {0.0f, 1.54f, 0.0f});
        draw_part(m, {0.40f, 0.40f, 0.40f}, {0.95f, 0.80f, 0.66f});

        glm::mat4 visor = glm::translate(base, {0.0f, 1.56f, 0.19f});
        draw_part(visor, {0.30f, 0.12f, 0.06f}, {0.15f, 0.22f, 0.30f});
    }

    // Left / Right Legs (pivot at hip y = 0.64)
    for (int side : {-1, 1}) {
        const float angle = (side < 0 ? swing : -swing);
        glm::mat4 m = glm::translate(base, {side * 0.14f, 0.64f, 0.0f});
        m = glm::rotate(m, glm::radians(angle), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::translate(m, {0.0f, -0.32f, 0.0f});
        draw_part(m, {0.20f, 0.64f, 0.22f}, {0.22f, 0.28f, 0.38f});
    }

    // Left / Right Arms (pivot at shoulder y = 1.24)
    for (int side : {-1, 1}) {
        const float angle = (side < 0 ? -swing : swing) * 0.85f;
        glm::mat4 m = glm::translate(base, {side * 0.36f, 1.26f, 0.0f});
        m = glm::rotate(m, glm::radians(angle), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::translate(m, {0.0f, -0.26f, 0.0f});
        draw_part(m, {0.16f, 0.56f, 0.18f}, {0.28f, 0.66f, 0.96f});
    }
}
