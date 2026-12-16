#include "game/weapons.hpp"
#include "gfx/mesh.hpp"
#include "gfx/shader.hpp"
#include "gfx/texture.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace {

constexpr std::array<WeaponSpec, kWeaponCount> kSpecs = {{
    // id, name, shortTag, auto, melee, proj, mag, res, pellets, dmg, imp, interval, reload, spread, range, recoil, color
    {WeaponId::Fists,   "FISTS",   "MELEE", false, true,  false,  0,   0, 1,  35.0f, 15.0f, 0.34f, 0.0f, 0.0f,  2.7f, 0.14f, {0.92f, 0.78f, 0.65f}},
    {WeaponId::Pistol,  "PISTOL",  "9MM",   false, false, false, 12,  96, 1,  30.0f, 11.0f, 0.22f, 1.0f, 0.8f, 85.0f, 0.11f, {0.35f, 0.78f, 0.96f}},
    {WeaponId::SMG,     "SMG",     "9MM",   true,  false, false, 30, 180, 1,  17.0f,  6.5f, 0.08f, 1.2f, 2.4f, 65.0f, 0.07f, {0.98f, 0.72f, 0.25f}},
    {WeaponId::Shotgun, "SHOTGUN", "12G",   false, false, false,  8,  40, 7,  16.0f,  8.5f, 0.70f, 1.4f, 6.2f, 42.0f, 0.24f, {0.95f, 0.42f, 0.32f}},
    {WeaponId::Rifle,   "CARBINE", "5.56",  true,  false, false, 30, 150, 1,  26.0f, 11.5f, 0.11f, 1.3f, 1.1f, 105.0f,0.10f, {0.42f, 0.92f, 0.55f}},
    {WeaponId::RPG,     "RPG",     "ROCKET",false, false, true,   1,   8, 1, 160.0f, 30.0f, 1.05f, 1.7f, 0.3f, 120.0f,0.32f, {0.96f, 0.30f, 0.30f}},
}};

} // namespace

const WeaponSpec& get_weapon_spec(WeaponId id) {
    const int idx = std::clamp(static_cast<int>(id), 0, kWeaponCount - 1);
    return kSpecs[static_cast<size_t>(idx)];
}

void WeaponInventory::reset_defaults() {
    current = WeaponId::Pistol;
    for (int i = 0; i < kWeaponCount; ++i) {
        const auto& sp = kSpecs[static_cast<size_t>(i)];
        slots[static_cast<size_t>(i)] = {sp.magSize, sp.startReserve, true};
    }
    fireCooldown = 0.0f;
    reloadTimer = 0.0f;
    recoilOffset = 0.0f;
    switchAnim = 0.2f;
    muzzleFlashTimer = 0.0f;
    meleeSwingTimer = 0.0f;
    reloading = false;
}

const WeaponSpec& WeaponInventory::current_spec() const {
    return get_weapon_spec(current);
}

WeaponSlotState& WeaponInventory::current_slot() {
    return slots[static_cast<size_t>(current)];
}

const WeaponSlotState& WeaponInventory::current_slot() const {
    return slots[static_cast<size_t>(current)];
}

bool WeaponInventory::can_fire() const {
    if (fireCooldown > 0.0f || reloading || switchAnim > 0.12f) {
        return false;
    }
    const auto& sp = current_spec();
    if (sp.melee) return true;
    return current_slot().magAmmo > 0;
}

bool WeaponInventory::start_reload() {
    const auto& sp = current_spec();
    auto& st = current_slot();
    if (sp.melee || reloading || st.magAmmo >= sp.magSize || st.reserveAmmo <= 0) {
        return false;
    }
    reloading = true;
    reloadTimer = sp.reloadDuration;
    return true;
}

void WeaponInventory::select(WeaponId id) {
    if (id == current) return;
    current = id;
    reloading = false;
    reloadTimer = 0.0f;
    switchAnim = 0.22f;
}

void WeaponInventory::cycle(int delta) {
    int idx = (static_cast<int>(current) + delta) % kWeaponCount;
    if (idx < 0) idx += kWeaponCount;
    select(static_cast<WeaponId>(idx));
}

void WeaponInventory::add_ammo_bonus() {
    for (int i = 0; i < kWeaponCount; ++i) {
        const auto& sp = kSpecs[static_cast<size_t>(i)];
        if (!sp.melee) {
            slots[static_cast<size_t>(i)].reserveAmmo += std::max(2, sp.magSize * 2);
        }
    }
}

void WeaponInventory::tick_timers(float dt) {
    fireCooldown = std::max(0.0f, fireCooldown - dt);
    muzzleFlashTimer = std::max(0.0f, muzzleFlashTimer - dt);
    meleeSwingTimer = std::max(0.0f, meleeSwingTimer - dt);
    switchAnim = std::max(0.0f, switchAnim - dt);
    recoilOffset *= std::exp(-16.0f * dt);

    if (reloading) {
        reloadTimer -= dt;
        if (reloadTimer <= 0.0f) {
            reloading = false;
            reloadTimer = 0.0f;
            const auto& sp = current_spec();
            auto& st = current_slot();
            const int needed = sp.magSize - st.magAmmo;
            const int take = std::min(needed, st.reserveAmmo);
            st.magAmmo += take;
            st.reserveAmmo -= take;
        }
    }
}

void render_weapon_model(Shader& shader,
                         const Mesh& boxMesh,
                         const Mesh& cylinderMesh,
                         const Texture2D& whiteTex,
                         WeaponId id,
                         const glm::mat4& rootTransform,
                         bool showMuzzleFlash) {
    whiteTex.bind(0);
    shader.set_int("uTexture", 0);
    shader.set_vec2("uTexScale", {1.0f, 1.0f});

    auto draw_box = [&](glm::vec3 offset, glm::vec3 size, glm::vec3 color) {
        glm::mat4 m = glm::translate(rootTransform, offset);
        m = glm::scale(m, size);
        shader.set_mat4("uModel", m);
        shader.set_vec3("uColor", color);
        boxMesh.draw();
    };

    auto draw_barrel = [&](glm::vec3 offset, float radius, float length, glm::vec3 color) {
        glm::mat4 m = glm::translate(rootTransform, offset);
        m = glm::rotate(m, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::scale(m, {radius * 2.0f, length, radius * 2.0f});
        shader.set_mat4("uModel", m);
        shader.set_vec3("uColor", color);
        cylinderMesh.draw();
    };

    glm::vec3 muzzlePos(0.0f, 0.04f, -0.35f);

    switch (id) {
    case WeaponId::Fists:
        draw_box({0.0f, 0.0f, -0.05f}, {0.14f, 0.14f, 0.16f}, {0.92f, 0.78f, 0.65f});
        return;

    case WeaponId::Pistol:
        draw_box({0.0f, 0.04f, -0.08f}, {0.06f, 0.07f, 0.28f}, {0.22f, 0.24f, 0.28f});
        draw_box({0.0f, -0.05f, 0.02f}, {0.05f, 0.14f, 0.07f}, {0.15f, 0.15f, 0.17f});
        muzzlePos = {0.0f, 0.05f, -0.25f};
        break;

    case WeaponId::SMG:
        draw_box({0.0f, 0.03f, -0.10f}, {0.07f, 0.09f, 0.34f}, {0.18f, 0.20f, 0.24f});
        draw_box({0.0f, -0.09f, -0.02f}, {0.045f, 0.20f, 0.06f}, {0.12f, 0.13f, 0.15f});
        draw_barrel({0.0f, 0.04f, -0.32f}, 0.018f, 0.14f, {0.32f, 0.34f, 0.38f});
        muzzlePos = {0.0f, 0.04f, -0.41f};
        break;

    case WeaponId::Shotgun:
        draw_box({0.0f, 0.00f, 0.10f}, {0.07f, 0.10f, 0.24f}, {0.52f, 0.30f, 0.16f});
        draw_box({0.0f, 0.03f, -0.10f}, {0.075f, 0.085f, 0.26f}, {0.20f, 0.22f, 0.25f});
        draw_barrel({0.0f, 0.05f, -0.36f}, 0.022f, 0.38f, {0.28f, 0.30f, 0.33f});
        draw_box({0.0f, -0.01f, -0.28f}, {0.06f, 0.055f, 0.18f}, {0.48f, 0.28f, 0.14f});
        muzzlePos = {0.0f, 0.05f, -0.57f};
        break;

    case WeaponId::Rifle:
        draw_box({0.0f, 0.02f, 0.12f}, {0.065f, 0.095f, 0.22f}, {0.14f, 0.16f, 0.18f});
        draw_box({0.0f, 0.03f, -0.10f}, {0.07f, 0.09f, 0.34f}, {0.22f, 0.25f, 0.28f});
        draw_box({0.0f, -0.09f, -0.09f}, {0.045f, 0.18f, 0.07f}, {0.16f, 0.17f, 0.19f});
        draw_box({0.0f, 0.095f, -0.06f}, {0.04f, 0.04f, 0.12f}, {0.12f, 0.13f, 0.15f});
        draw_barrel({0.0f, 0.04f, -0.40f}, 0.018f, 0.30f, {0.32f, 0.34f, 0.38f});
        muzzlePos = {0.0f, 0.04f, -0.57f};
        break;

    case WeaponId::RPG:
        draw_barrel({0.0f, 0.04f, -0.10f}, 0.065f, 0.86f, {0.28f, 0.42f, 0.26f});
        draw_box({0.0f, -0.07f, -0.02f}, {0.05f, 0.13f, 0.07f}, {0.18f, 0.18f, 0.20f});
        // Warhead cone/box protruding from front
        draw_barrel({0.0f, 0.04f, -0.58f}, 0.045f, 0.16f, {0.72f, 0.22f, 0.20f});
        muzzlePos = {0.0f, 0.04f, -0.68f};
        break;

    default:
        break;
    }

    if (showMuzzleFlash) {
        draw_box(muzzlePos, {0.11f, 0.11f, 0.14f}, {1.0f, 0.85f, 0.30f});
        draw_box(muzzlePos, {0.17f, 0.05f, 0.05f}, {1.0f, 0.65f, 0.15f});
        draw_box(muzzlePos, {0.05f, 0.17f, 0.05f}, {1.0f, 0.65f, 0.15f});
    }
}
