#pragma once

#include "game/weapons.hpp"
#include <glm/vec3.hpp>

class Camera;
class InputManager;
class Shader;
class World;

/// Player controller with GTA-style weapons, health/armor/cash/wanted state,
/// platform riding, and 1st/3rd-person procedural animations.
class Player {
public:
    void init(const glm::vec3& spawnPos);
    void reset(const glm::vec3& spawnPos, bool fullReset);

    void handle_look(const InputManager& input, Camera& camera);
    void fixed_update(const InputManager& input, Camera& camera, World& world, float dt);
    void apply_external_damage(float dmg, const glm::vec3& knockback);

    void render_third_person(Shader& shader, const World& world) const;
    void render_first_person_viewmodel(Shader& shader, const Camera& camera, const World& world) const;

    glm::vec3 eye_position() const;
    const glm::vec3& position() const { return m_position; }
    bool is_grounded() const { return m_grounded; }

    WeaponInventory& weapons() { return m_weapons; }
    const WeaponInventory& weapons() const { return m_weapons; }

    float health() const { return m_health; }
    float max_health() const { return m_maxHealth; }
    float armor() const { return m_armor; }
    float max_armor() const { return m_maxArmor; }
    int cash() const { return m_cash; }
    int wanted_stars() const { return m_wantedStars; }
    float hit_marker_timer() const { return m_hitMarkerTimer; }
    float damage_flash_timer() const { return m_damageFlashTimer; }

private:
    void try_fire(const InputManager& input, Camera& camera, World& world);

    glm::vec3 m_spawnPos{0.0f, 1.2f, 10.0f};
    glm::vec3 m_position{0.0f, 1.2f, 10.0f};
    glm::vec3 m_velocity{0.0f};
    glm::vec3 m_halfExtents{0.35f, 0.90f, 0.35f};

    float m_bodyYawDeg = 180.0f;
    float m_walkPhase = 0.0f;
    float m_idleTime = 0.0f;
    float m_moveSpeedRatio = 0.0f;
    float m_landSquash = 0.0f;
    bool m_grounded = false;
    int m_standingPlatformIndex = -1;

    WeaponInventory m_weapons;
    float m_health = 100.0f;
    float m_maxHealth = 100.0f;
    float m_armor = 50.0f;
    float m_maxArmor = 100.0f;
    int m_cash = 250;
    int m_wantedStars = 0;
    float m_wantedDecayTimer = 0.0f;
    float m_hitMarkerTimer = 0.0f;
    float m_damageFlashTimer = 0.0f;
};
