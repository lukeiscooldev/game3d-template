#pragma once

#include <array>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <string_view>

class Mesh;
class Shader;
class Texture2D;

enum class WeaponId : int {
    Fists = 0,
    Pistol,
    SMG,
    Shotgun,
    Rifle,
    RPG,
    Count
};

constexpr int kWeaponCount = static_cast<int>(WeaponId::Count);

struct WeaponSpec {
    WeaponId id = WeaponId::Fists;
    std::string_view name;
    std::string_view shortTag;
    bool automatic = false;
    bool melee = false;
    bool projectile = false;

    int magSize = 0;
    int startReserve = 0;
    int pellets = 1;
    float damage = 20.0f;
    float impulse = 8.0f;
    float fireInterval = 0.25f;
    float reloadDuration = 1.1f;
    float spreadDeg = 0.5f;
    float range = 90.0f;
    float recoilKick = 0.12f;
    glm::vec3 accentColor{1.0f};
};

struct WeaponSlotState {
    int magAmmo = 0;
    int reserveAmmo = 0;
    bool unlocked = true;
};

struct WeaponInventory {
    WeaponId current = WeaponId::Pistol;
    std::array<WeaponSlotState, kWeaponCount> slots{};

    float fireCooldown = 0.0f;
    float reloadTimer = 0.0f;
    float recoilOffset = 0.0f;
    float switchAnim = 0.0f;
    float muzzleFlashTimer = 0.0f;
    float meleeSwingTimer = 0.0f;
    bool reloading = false;

    void reset_defaults();
    const WeaponSpec& current_spec() const;
    WeaponSlotState& current_slot();
    const WeaponSlotState& current_slot() const;

    bool can_fire() const;
    bool start_reload();
    void select(WeaponId id);
    void cycle(int delta);
    void add_ammo_bonus();
    void tick_timers(float dt);
};

const WeaponSpec& get_weapon_spec(WeaponId id);

/// Renders the 3D weapon model either in 1st-person camera space or attached to a 3rd-person hand transform.
void render_weapon_model(Shader& shader,
                         const Mesh& boxMesh,
                         const Mesh& cylinderMesh,
                         const Texture2D& whiteTex,
                         WeaponId id,
                         const glm::mat4& rootTransform,
                         bool showMuzzleFlash);
