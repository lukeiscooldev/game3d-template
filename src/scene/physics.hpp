#pragma once

#include <glm/vec3.hpp>
#include <vector>

/// Axis-aligned bounding box defined by minimum and maximum world coordinates.
struct AABB {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    bool intersects(const AABB& other) const;
    static AABB from_center_extents(const glm::vec3& center, const glm::vec3& halfExtents);
};

/// Sweeps/resolves a moving AABB against static world boxes and returns grounded state.
struct CollisionResult {
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};
    bool grounded = false;
};

CollisionResult resolve_aabb_movement(const glm::vec3& pos,
                                      const glm::vec3& halfExtents,
                                      const glm::vec3& velocity,
                                      float dt,
                                      const std::vector<AABB>& worldBoxes);

/// Casts a ray against world AABBs and returns the closest hit distance in [0, maxDist].
float raycast_aabbs(const glm::vec3& origin,
                    const glm::vec3& dir,
                    float maxDist,
                    const std::vector<AABB>& worldBoxes);
