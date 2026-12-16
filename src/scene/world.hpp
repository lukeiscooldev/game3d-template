#pragma once

#include "game/weapons.hpp"
#include "gfx/mesh.hpp"
#include "gfx/texture.hpp"
#include "scene/entity.hpp"
#include "scene/physics.hpp"
#include <glm/vec3.hpp>
#include <vector>

class Shader;

struct MovingPlatform {
    glm::vec3 startPos{0.0f};
    glm::vec3 endPos{0.0f};
    glm::vec3 size{3.0f, 0.5f, 3.0f};
    glm::vec3 color{0.32f, 0.72f, 0.88f};
    float speed = 0.7f;
    float phase = 0.0f;
    glm::vec3 currentPos{0.0f};
    glm::vec3 delta{0.0f};
};

struct ShotOutcome {
    bool hitSomething = false;
    int cashGained = 0;
    int wantedGained = 0;
};

/// Owns active map geometry, physics props, moving platforms, NPCs, pickups, and VFX.
class World {
public:
    void init();
    void destroy();
    void load_map(MapId mapId);
    MapId current_map() const { return m_mapId; }

    void update(float elapsed,
                float dt,
                const glm::vec3& playerPos,
                int wantedStars,
                float& outPlayerDamage,
                glm::vec3& outPlayerKnockback);

    void render(Shader& shader) const;

    ShotOutcome fire_weapon(const WeaponSpec& spec,
                            const glm::vec3& rayOrigin,
                            const glm::vec3& rayDir,
                            const glm::vec3& muzzleOrigin);

    void spawn_particles(const glm::vec3& pos,
                         const glm::vec3& baseVel,
                         const glm::vec3& color,
                         int count,
                         float spread,
                         float size,
                         float life,
                         float gravityScale = 1.0f);

    void trigger_explosion(const glm::vec3& center,
                           float radius,
                           float maxDamage,
                           float maxImpulse,
                           const glm::vec3& playerPos,
                           float& outPlayerDamage,
                           glm::vec3& outPlayerKnockback,
                           int& outCashGained,
                           int& outWantedGained);

    WorldRayHit raycast_world(const glm::vec3& origin,
                              const glm::vec3& dir,
                              float maxDist,
                              bool includeTargets) const;

    glm::vec3 spawn_point() const { return m_spawnPoint; }
    const std::vector<AABB>& solid_colliders() const { return m_solidColliders; }
    const std::vector<RampCollider>& ramps() const { return m_ramps; }
    const std::vector<MovingPlatformState>& platform_states() const { return m_platformStates; }
    std::vector<RigidProp>& rigid_props() { return m_props; }
    const std::vector<RigidProp>& rigid_props() const { return m_props; }
    std::vector<Pickup>& pickups() { return m_pickups; }
    const std::vector<Pickup>& pickups() const { return m_pickups; }
    const std::vector<TargetActor>& targets() const { return m_targets; }
    const std::vector<Entity>& entities() const { return m_entities; }

    int collected_crystals() const { return m_collectedCrystals; }
    int total_crystals() const { return m_totalCrystals; }
    void increment_crystals() { ++m_collectedCrystals; }

    const Mesh& box_mesh() const { return m_unitBox; }
    const Mesh& cylinder_mesh() const { return m_unitCylinder; }
    const Texture2D& white_tex() const { return m_whiteTex; }

private:
    void build_test_arena();
    void build_downtown_city();

    void add_static_box(const glm::vec3& center,
                        const glm::vec3& size,
                        const glm::vec3& color,
                        const Texture2D* tex,
                        glm::vec2 texScale = {1.0f, 1.0f},
                        bool solid = true);
    void add_ramp(const glm::vec3& center,
                  const glm::vec3& size,
                  SlopeDir dir,
                  const glm::vec3& color,
                  const Texture2D* tex);
    void add_bounce_pad(const glm::vec3& center, const glm::vec3& size);
    void add_moving_platform(const glm::vec3& a, const glm::vec3& b, const glm::vec3& size,
                             float speed, float phase, const glm::vec3& color);
    void add_prop(const glm::vec3& pos, const glm::vec3& size, float mass,
                  const glm::vec3& color, bool explosive, bool isBarrel);
    void add_pickup(PickupKind kind, const glm::vec3& pos, int value, float phase);
    void add_target(const glm::vec3& patrolA, const glm::vec3& patrolB,
                    float speed, bool isRival, const glm::vec3& shirtCol);
    void rebuild_static_colliders();

    MapId m_mapId = MapId::TestArena;
    glm::vec3 m_spawnPoint{0.0f, 1.2f, 8.0f};
    float m_groundExtent = 100.0f;
    const Texture2D* m_groundTex = nullptr;
    glm::vec3 m_groundColor{0.58f, 0.66f, 0.72f};
    glm::vec2 m_groundTexScale{28.0f, 28.0f};

    Mesh m_groundPlane;
    Mesh m_unitBox;
    Mesh m_unitWedge;
    Mesh m_unitCylinder;
    Mesh m_unitSphere;
    Mesh m_crystalMesh;

    Texture2D m_whiteTex;
    Texture2D m_checkerTex;
    Texture2D m_gridTex;
    Texture2D m_crateTex;
    Texture2D m_asphaltTex;
    Texture2D m_roadStripeTex;
    Texture2D m_sidewalkTex;
    Texture2D m_facadeTex;
    Texture2D m_barrelTex;

    std::vector<Entity> m_entities;
    std::vector<AABB> m_solidColliders;
    std::vector<RampCollider> m_ramps;
    std::vector<MovingPlatform> m_movingPlatforms;
    std::vector<MovingPlatformState> m_platformStates;
    std::vector<RigidProp> m_props;
    std::vector<Pickup> m_pickups;
    std::vector<TargetActor> m_targets;
    std::vector<Projectile> m_projectiles;
    std::vector<TracerBeam> m_tracers;
    std::vector<Particle> m_particles;

    int m_collectedCrystals = 0;
    int m_totalCrystals = 0;
};
