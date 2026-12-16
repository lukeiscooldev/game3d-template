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
    m_weapons.reset_defaults();
    reset(spawnPos, true);
}

void Player::reset(const glm::vec3& spawnPos, bool fullReset) {
    m_spawnPos = spawnPos;
    m_position = spawnPos;
    m_velocity = glm::vec3(0.0f);
    m_bodyYawDeg = 180.0f;
    m_walkPhase = 0.0f;
    m_moveSpeedRatio = 0.0f;
    m_landSquash = 0.0f;
    m_grounded = false;
    m_standingPlatformIndex = -1;

    m_health = m_maxHealth;
    m_armor = 50.0f;
    m_wantedStars = 0;
    m_wantedDecayTimer = 0.0f;
    m_hitMarkerTimer = 0.0f;
    m_damageFlashTimer = 0.0f;

    if (fullReset) {
        m_cash = 250;
        m_weapons.reset_defaults();
    }
}

glm::vec3 Player::eye_position() const {
    return m_position + glm::vec3(0.0f, 0.68f - m_landSquash * 0.14f, 0.0f);
}

void Player::handle_look(const InputManager& input, Camera& camera) {
    const glm::vec2 delta = input.look_delta();
    if (delta.x != 0.0f || delta.y != 0.0f) {
        constexpr float kSensitivity = 0.16f;
        camera.add_rotation(delta.x * kSensitivity, -delta.y * kSensitivity);
    }
}

void Player::apply_external_damage(float dmg, const glm::vec3& knockback) {
    m_velocity += knockback;
    if (dmg <= 0.0f) return;

    m_damageFlashTimer = 0.35f;
    if (m_armor > 0.0f) {
        const float absorbed = std::min(m_armor, dmg * 0.65f);
        m_armor -= absorbed;
        dmg -= absorbed;
    }
    m_health -= dmg;
    if (m_health <= 0.0f) {
        reset(m_spawnPos, false);
    }
}

void Player::try_fire(const InputManager& input, Camera& camera, World& world) {
    const WeaponSpec& spec = m_weapons.current_spec();
    const bool wantsFire = spec.automatic ? input.fire_held() : input.fire_pressed();
    if (!wantsFire) return;

    if (!m_weapons.can_fire()) {
        if (!spec.melee && m_weapons.current_slot().magAmmo == 0 && !m_weapons.reloading) {
            m_weapons.start_reload();
        }
        return;
    }

    if (!spec.melee) {
        --m_weapons.current_slot().magAmmo;
        if (m_weapons.current_slot().magAmmo == 0 && m_weapons.current_slot().reserveAmmo > 0) {
            m_weapons.start_reload();
        }
    }

    m_weapons.fireCooldown = spec.fireInterval;
    m_weapons.recoilOffset = spec.recoilKick;
    if (spec.melee) {
        m_weapons.meleeSwingTimer = 0.25f;
    } else {
        m_weapons.muzzleFlashTimer = 0.055f;
    }

    camera.add_rotation(0.0f, spec.recoilKick * 8.5f);

    const glm::vec3 rayOrigin = camera.is_first_person()
        ? eye_position()
        : (camera.position() + camera.forward_3d() * 1.2f);
    const glm::vec3 rayDir = camera.forward_3d();
    const glm::vec3 muzzleOrigin = camera.is_first_person()
        ? (eye_position() + camera.right_xz() * 0.25f - glm::vec3(0, 0.16f, 0) + rayDir * 0.45f)
        : (m_position + glm::vec3(0, 0.40f, 0) + camera.right_xz() * 0.32f + rayDir * 0.55f);

    const ShotOutcome out = world.fire_weapon(spec, rayOrigin, rayDir, muzzleOrigin);
    if (out.hitSomething) {
        m_hitMarkerTimer = 0.16f;
    }
    if (out.cashGained > 0) {
        m_cash += out.cashGained;
    }
    if (out.wantedGained > 0) {
        m_wantedStars = std::min(5, m_wantedStars + out.wantedGained);
        m_wantedDecayTimer = 18.0f;
    }
}

void Player::fixed_update(const InputManager& input, Camera& camera, World& world, float dt) {
    m_idleTime += dt;
    m_hitMarkerTimer = std::max(0.0f, m_hitMarkerTimer - dt);
    m_damageFlashTimer = std::max(0.0f, m_damageFlashTimer - dt);
    m_landSquash *= std::exp(-12.0f * dt);
    m_weapons.tick_timers(dt);

    if (m_wantedStars > 0) {
        m_wantedDecayTimer -= dt;
        if (m_wantedDecayTimer <= 0.0f) {
            --m_wantedStars;
            m_wantedDecayTimer = 14.0f;
        }
    }

    // Weapon switching & reload
    if (input.selected_weapon_slot() >= 0) {
        m_weapons.select(static_cast<WeaponId>(input.selected_weapon_slot()));
    }
    if (input.weapon_cycle_delta() != 0) {
        m_weapons.cycle(input.weapon_cycle_delta());
    }
    if (input.reload_pressed()) {
        m_weapons.start_reload();
    }

    try_fire(input, camera, world);

    // Carry player by moving platform delta if standing on one
    if (m_grounded && m_standingPlatformIndex >= 0 &&
        m_standingPlatformIndex < static_cast<int>(world.platform_states().size())) {
        m_position += world.platform_states()[static_cast<size_t>(m_standingPlatformIndex)].delta;
    }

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

    const float maxSpeed = input.sprint_held() ? 10.8f : 6.6f;
    const glm::vec3 targetVelXZ = wishDir * (std::min(wishLen, 1.0f) * maxSpeed);

    const float accel = m_grounded ? 16.0f : 6.5f;
    const float blend = 1.0f - std::exp(-accel * dt);
    m_velocity.x += (targetVelXZ.x - m_velocity.x) * blend;
    m_velocity.z += (targetVelXZ.z - m_velocity.z) * blend;

    if (m_grounded && input.jump_pressed()) {
        m_velocity.y = 9.2f;
        m_grounded = false;
        m_standingPlatformIndex = -1;
        world.spawn_particles(m_position - glm::vec3(0, m_halfExtents.y, 0),
                              {0, 1.2f, 0}, {0.82f, 0.82f, 0.86f}, 5, 2.2f, 0.12f, 0.3f, 0.5f);
    }

    const float prevVelY = m_velocity.y;
    const bool wasGrounded = m_grounded;
    m_velocity.y -= 22.0f * dt;

    const CollisionResult res = resolve_character_movement(
        m_position,
        m_halfExtents,
        m_velocity,
        dt,
        world.solid_colliders(),
        world.ramps(),
        world.platform_states(),
        world.rigid_props());

    m_position = res.position;
    m_velocity = res.velocity;
    m_grounded = res.grounded;
    m_standingPlatformIndex = res.standingPlatformIndex;

    if (!wasGrounded && m_grounded && prevVelY < -6.0f) {
        m_landSquash = std::min(1.0f, (-prevVelY - 6.0f) / 14.0f);
        world.spawn_particles(m_position - glm::vec3(0, m_halfExtents.y, 0),
                              {0, 1.5f, 0}, {0.80f, 0.80f, 0.84f}, 7, 2.8f, 0.14f, 0.35f, 0.7f);
    }

    if (m_position.y < -18.0f) {
        reset(m_spawnPos, false);
    }

    // Update character yaw (face camera aim when shooting/holding weapon, else movement direction)
    const float horizSpeed = glm::length(glm::vec2(m_velocity.x, m_velocity.z));
    m_moveSpeedRatio = std::clamp(horizSpeed / 6.6f, 0.0f, 1.5f);
    const float camYawModel = 90.0f - camera.yaw_deg();
    if (m_weapons.muzzleFlashTimer > 0.0f || m_weapons.meleeSwingTimer > 0.0f || input.fire_held()) {
        m_bodyYawDeg = lerp_angle_deg(m_bodyYawDeg, camYawModel, 1.0f - std::exp(-18.0f * dt));
    } else if (horizSpeed > 0.35f) {
        const float moveYaw = glm::degrees(std::atan2(m_velocity.x, m_velocity.z));
        m_bodyYawDeg = lerp_angle_deg(m_bodyYawDeg, moveYaw, 1.0f - std::exp(-12.0f * dt));
    }

    if (horizSpeed > 0.35f) {
        m_walkPhase += horizSpeed * dt * 2.2f;
    } else {
        m_walkPhase = 0.0f;
    }

    // Interact with Bounce Pads
    const AABB feetProbe = AABB::from_center_extents(
        m_position - glm::vec3(0.0f, m_halfExtents.y + 0.08f, 0.0f),
        {m_halfExtents.x * 0.9f, 0.12f, m_halfExtents.z * 0.9f});
    for (const Entity& e : world.entities()) {
        if (e.kind == EntityKind::BouncePad && e.active) {
            const AABB padBox = AABB::from_center_extents(e.position, e.scale * 0.5f);
            if (feetProbe.intersects(padBox) && m_velocity.y <= 0.2f) {
                m_velocity.y = 15.0f;
                m_grounded = false;
                m_standingPlatformIndex = -1;
                world.spawn_particles(e.position + glm::vec3(0, 0.3f, 0),
                                      {0, 3.0f, 0}, {0.25f, 0.95f, 0.85f}, 10, 3.0f, 0.14f, 0.4f, 0.4f);
            }
        }
    }

    // Collect Pickups
    const AABB playerBox = AABB::from_center_extents(m_position, m_halfExtents + glm::vec3(0.25f));
    for (Pickup& pk : world.pickups()) {
        if (!pk.active) continue;
        const AABB pkBox = AABB::from_center_extents(pk.position, glm::vec3(0.55f));
        if (!playerBox.intersects(pkBox)) continue;

        pk.active = false;
        switch (pk.kind) {
        case PickupKind::Crystal:
            world.increment_crystals();
            m_cash += 100;
            world.spawn_particles(pk.position, {0, 2.5f, 0}, {0.30f, 0.95f, 0.65f}, 10, 3.0f, 0.14f, 0.45f, 0.3f);
            break;
        case PickupKind::Cash:
            m_cash += pk.value;
            world.spawn_particles(pk.position, {0, 2.0f, 0}, {0.25f, 0.90f, 0.40f}, 8, 2.5f, 0.12f, 0.4f, 0.3f);
            break;
        case PickupKind::Health:
            m_health = std::min(m_maxHealth, m_health + static_cast<float>(pk.value));
            world.spawn_particles(pk.position, {0, 2.0f, 0}, {0.95f, 0.30f, 0.35f}, 8, 2.5f, 0.12f, 0.4f, 0.3f);
            break;
        case PickupKind::Armor:
            m_armor = std::min(m_maxArmor, m_armor + static_cast<float>(pk.value));
            world.spawn_particles(pk.position, {0, 2.0f, 0}, {0.30f, 0.80f, 0.98f}, 8, 2.5f, 0.12f, 0.4f, 0.3f);
            break;
        case PickupKind::Ammo:
            m_weapons.add_ammo_bonus();
            world.spawn_particles(pk.position, {0, 2.0f, 0}, {0.95f, 0.78f, 0.25f}, 8, 2.5f, 0.12f, 0.4f, 0.3f);
            break;
        }
    }
}

void Player::render_third_person(Shader& shader, const World& world) const {
    const Mesh& box = world.box_mesh();
    world.white_tex().bind(0);
    shader.set_int("uTexture", 0);
    shader.set_vec2("uTexScale", {1.0f, 1.0f});

    const glm::vec3 feetPos = m_position - glm::vec3(0.0f, m_halfExtents.y, 0.0f);
    glm::mat4 base(1.0f);
    base = glm::translate(base, feetPos);
    base = glm::rotate(base, glm::radians(m_bodyYawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    const float squashY = 1.0f - m_landSquash * 0.12f;
    const float squashXZ = 1.0f + m_landSquash * 0.08f;
    base = glm::scale(base, {squashXZ, squashY, squashXZ});

    const float breathe = std::sin(m_idleTime * 2.4f) * 0.015f;
    const float swing = m_grounded
        ? std::sin(m_walkPhase) * 34.0f * std::min(m_moveSpeedRatio, 1.15f)
        : 24.0f;

    auto draw_part = [&](const glm::mat4& local, const glm::vec3& size, const glm::vec3& color) {
        shader.set_mat4("uModel", glm::scale(local, size));
        shader.set_vec3("uColor", color);
        box.draw();
    };

    // Torso
    draw_part(glm::translate(base, {0.0f, 0.98f + breathe, 0.0f}), {0.52f, 0.68f, 0.28f}, {0.18f, 0.54f, 0.88f});

    // Head + sunglasses/visor
    draw_part(glm::translate(base, {0.0f, 1.54f + breathe, 0.0f}), {0.40f, 0.40f, 0.40f}, {0.95f, 0.80f, 0.66f});
    draw_part(glm::translate(base, {0.0f, 1.56f + breathe, 0.19f}), {0.30f, 0.11f, 0.06f}, {0.10f, 0.12f, 0.16f});

    // Legs
    for (int side : {-1, 1}) {
        const float angle = (side < 0 ? swing : -swing);
        glm::mat4 m = glm::translate(base, {side * 0.14f, 0.64f, 0.0f});
        m = glm::rotate(m, glm::radians(angle), glm::vec3(1.0f, 0.0f, 0.0f));
        draw_part(glm::translate(m, {0.0f, -0.32f, 0.0f}), {0.20f, 0.64f, 0.22f}, {0.18f, 0.22f, 0.30f});
    }

    // Left Arm
    {
        glm::mat4 m = glm::translate(base, {-0.36f, 1.26f + breathe, 0.0f});
        m = glm::rotate(m, glm::radians(-swing * 0.85f), glm::vec3(1.0f, 0.0f, 0.0f));
        draw_part(glm::translate(m, {0.0f, -0.26f, 0.0f}), {0.16f, 0.56f, 0.18f}, {0.24f, 0.62f, 0.94f});
    }

    // Right Arm + Equipped Weapon
    {
        glm::mat4 arm = glm::translate(base, {0.36f, 1.26f + breathe, 0.0f});
        const bool holdingGun = !m_weapons.current_spec().melee;
        if (holdingGun) {
            const float aimPitch = -82.0f - m_weapons.recoilOffset * 45.0f;
            arm = glm::rotate(arm, glm::radians(aimPitch), glm::vec3(1.0f, 0.0f, 0.0f));
        } else {
            const float punch = (m_weapons.meleeSwingTimer > 0.0f)
                ? -std::sin((m_weapons.meleeSwingTimer / 0.25f) * 3.14159f) * 95.0f
                : swing * 0.85f;
            arm = glm::rotate(arm, glm::radians(punch), glm::vec3(1.0f, 0.0f, 0.0f));
        }
        draw_part(glm::translate(arm, {0.0f, -0.26f, 0.0f}), {0.16f, 0.56f, 0.18f}, {0.24f, 0.62f, 0.94f});

        if (holdingGun) {
            // Attach weapon at hand facing forward (+Z in character space -> -Z in weapon local space)
            glm::mat4 hand = glm::translate(arm, {0.0f, -0.52f, 0.0f});
            hand = glm::rotate(hand, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            hand = glm::rotate(hand, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            render_weapon_model(shader,
                                world.box_mesh(),
                                world.cylinder_mesh(),
                                world.white_tex(),
                                m_weapons.current,
                                hand,
                                m_weapons.muzzleFlashTimer > 0.0f);
        }
    }
}

void Player::render_first_person_viewmodel(Shader& shader, const Camera& camera, const World& world) const {
    const glm::mat4 invView = glm::inverse(camera.view_matrix());

    const float bobX = std::cos(m_walkPhase * 0.5f) * 0.016f * std::min(m_moveSpeedRatio, 1.0f);
    const float bobY = std::abs(std::sin(m_walkPhase)) * 0.018f * std::min(m_moveSpeedRatio, 1.0f);
    const float switchDrop = (m_weapons.switchAnim / 0.22f) * 0.22f;
    const float reloadTilt = m_weapons.reloading ? std::sin(m_weapons.reloadTimer * 6.0f) * 20.0f - 28.0f : 0.0f;
    const float punchPush = (m_weapons.meleeSwingTimer > 0.0f)
        ? std::sin((m_weapons.meleeSwingTimer / 0.25f) * 3.14159f) * 0.35f
        : 0.0f;

    glm::mat4 local(1.0f);
    local = glm::translate(local, {
        0.28f + bobX,
        -0.25f - bobY - switchDrop - (m_weapons.reloading ? 0.08f : 0.0f),
        -0.48f + m_weapons.recoilOffset - punchPush
    });
    local = glm::rotate(local, glm::radians(m_weapons.recoilOffset * 90.0f + reloadTilt), glm::vec3(1.0f, 0.0f, 0.0f));

    const glm::mat4 worldWeapon = invView * local;
    render_weapon_model(shader,
                        world.box_mesh(),
                        world.cylinder_mesh(),
                        world.white_tex(),
                        m_weapons.current,
                        worldWeapon,
                        m_weapons.muzzleFlashTimer > 0.0f);
}
