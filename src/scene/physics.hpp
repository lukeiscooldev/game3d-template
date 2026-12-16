#pragma once

#include <glm/vec3.hpp>
#include <vector>

struct AABB {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    bool intersects(const AABB& other) const;
    static AABB from_center_extents(const glm::vec3& center, const glm::vec3& halfExtents);
};

enum class SlopeDir {
    PosX,
    NegX,
    PosZ,
    NegZ
};

struct RampCollider {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
    SlopeDir dir = SlopeDir::PosZ;

    float surface_y(float x, float z) const;
    float rotation_deg_y() const;
};

struct MovingPlatformState {
    AABB box;
    glm::vec3 delta{0.0f};
};

struct RigidProp {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    glm::vec3 rotationDeg{0.0f};
    glm::vec3 angularVel{0.0f};
    glm::vec3 halfExtents{0.5f};
    glm::vec3 color{0.9f};

    float mass = 1.0f;
    float restitution = 0.25f;
    float hp = 60.0f;
    float maxHp = 60.0f;
    float hitFlash = 0.0f;
    bool explosive = false;
    bool isBarrel = false;
    bool grounded = false;
    bool active = true;

    AABB aabb() const { return AABB::from_center_extents(position, halfExtents); }
};

struct CollisionResult {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    bool grounded = false;
    int standingPlatformIndex = -1;
};

CollisionResult resolve_character_movement(const glm::vec3& pos,
                                           const glm::vec3& halfExtents,
                                           const glm::vec3& velocity,
                                           float dt,
                                           const std::vector<AABB>& staticBoxes,
                                           const std::vector<RampCollider>& ramps,
                                           const std::vector<MovingPlatformState>& platforms,
                                           std::vector<RigidProp>& props);

void step_rigid_props(std::vector<RigidProp>& props,
                      float dt,
                      const std::vector<AABB>& staticBoxes,
                      const std::vector<RampCollider>& ramps,
                      const std::vector<MovingPlatformState>& platforms);

float raycast_aabbs(const glm::vec3& origin,
                    const glm::vec3& dir,
                    float maxDist,
                    const std::vector<AABB>& worldBoxes);

struct WorldRayHit {
    enum class Kind {
        None,
        Static,
        Prop,
        Target
    };

    bool hit = false;
    float dist = 0.0f;
    glm::vec3 point{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    Kind kind = Kind::None;
    int index = -1;
};

bool raycast_aabb_detail(const glm::vec3& origin,
                         const glm::vec3& dir,
                         float maxDist,
                         const AABB& box,
                         float& outDist,
                         glm::vec3& outNormal);
