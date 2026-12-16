#include "scene/physics.hpp"

#include <algorithm>
#include <cmath>

bool AABB::intersects(const AABB& other) const {
    return (min.x < other.max.x && max.x > other.min.x) &&
           (min.y < other.max.y && max.y > other.min.y) &&
           (min.z < other.max.z && max.z > other.min.z);
}

AABB AABB::from_center_extents(const glm::vec3& center, const glm::vec3& halfExtents) {
    return {center - halfExtents, center + halfExtents};
}

CollisionResult resolve_aabb_movement(const glm::vec3& pos,
                                      const glm::vec3& halfExtents,
                                      const glm::vec3& velocity,
                                      float dt,
                                      const std::vector<AABB>& worldBoxes) {
    CollisionResult res;
    res.position = pos;
    res.velocity = velocity;
    res.grounded = false;

    const glm::vec3 delta = velocity * dt;
    constexpr float kSkin = 0.001f;

    // Resolve X axis
    res.position.x += delta.x;
    AABB playerBox = AABB::from_center_extents(res.position, halfExtents);
    for (const AABB& box : worldBoxes) {
        if (playerBox.intersects(box)) {
            if (delta.x > 0.0f) {
                res.position.x = box.min.x - halfExtents.x - kSkin;
            } else if (delta.x < 0.0f) {
                res.position.x = box.max.x + halfExtents.x + kSkin;
            }
            res.velocity.x = 0.0f;
            playerBox = AABB::from_center_extents(res.position, halfExtents);
        }
    }

    // Resolve Z axis
    res.position.z += delta.z;
    playerBox = AABB::from_center_extents(res.position, halfExtents);
    for (const AABB& box : worldBoxes) {
        if (playerBox.intersects(box)) {
            if (delta.z > 0.0f) {
                res.position.z = box.min.z - halfExtents.z - kSkin;
            } else if (delta.z < 0.0f) {
                res.position.z = box.max.z + halfExtents.z + kSkin;
            }
            res.velocity.z = 0.0f;
            playerBox = AABB::from_center_extents(res.position, halfExtents);
        }
    }

    // Resolve Y axis (vertical / gravity)
    res.position.y += delta.y;
    playerBox = AABB::from_center_extents(res.position, halfExtents);
    for (const AABB& box : worldBoxes) {
        if (playerBox.intersects(box)) {
            if (delta.y > 0.0f) {
                res.position.y = box.min.y - halfExtents.y - kSkin;
            } else if (delta.y <= 0.0f) {
                res.position.y = box.max.y + halfExtents.y + kSkin;
                res.grounded = true;
            }
            res.velocity.y = 0.0f;
            playerBox = AABB::from_center_extents(res.position, halfExtents);
        }
    }

    return res;
}

float raycast_aabbs(const glm::vec3& origin,
                    const glm::vec3& dir,
                    float maxDist,
                    const std::vector<AABB>& worldBoxes) {
    float closest = maxDist;

    for (const AABB& box : worldBoxes) {
        float tmin = 0.0f;
        float tmax = closest;
        bool hit = true;

        for (int axis = 0; axis < 3; ++axis) {
            const float o = origin[axis];
            const float d = dir[axis];
            if (std::abs(d) < 1e-6f) {
                if (o < box.min[axis] || o > box.max[axis]) {
                    hit = false;
                    break;
                }
            } else {
                const float invD = 1.0f / d;
                float t1 = (box.min[axis] - o) * invD;
                float t2 = (box.max[axis] - o) * invD;
                if (t1 > t2) std::swap(t1, t2);
                tmin = std::max(tmin, t1);
                tmax = std::min(tmax, t2);
                if (tmin > tmax) {
                    hit = false;
                    break;
                }
            }
        }

        if (hit && tmin >= 0.0f && tmin < closest) {
            closest = tmin;
        }
    }

    return closest;
}
