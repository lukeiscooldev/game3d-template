#include "scene/physics.hpp"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>
#include <glm/vec2.hpp>

bool AABB::intersects(const AABB& other) const {
    return (min.x < other.max.x && max.x > other.min.x) &&
           (min.y < other.max.y && max.y > other.min.y) &&
           (min.z < other.max.z && max.z > other.min.z);
}

AABB AABB::from_center_extents(const glm::vec3& center, const glm::vec3& halfExtents) {
    return {center - halfExtents, center + halfExtents};
}

float RampCollider::surface_y(float x, float z) const {
    float t = 0.0f;
    switch (dir) {
    case SlopeDir::PosZ:
        t = (z - min.z) / std::max(max.z - min.z, 0.001f);
        break;
    case SlopeDir::NegZ:
        t = (max.z - z) / std::max(max.z - min.z, 0.001f);
        break;
    case SlopeDir::PosX:
        t = (x - min.x) / std::max(max.x - min.x, 0.001f);
        break;
    case SlopeDir::NegX:
        t = (max.x - x) / std::max(max.x - min.x, 0.001f);
        break;
    }
    t = std::clamp(t, 0.0f, 1.0f);
    return min.y + t * (max.y - min.y);
}

float RampCollider::rotation_deg_y() const {
    // Mesh::create_wedge rises toward +Z at 0 deg
    switch (dir) {
    case SlopeDir::PosZ: return 0.0f;
    case SlopeDir::PosX: return 90.0f;
    case SlopeDir::NegZ: return 180.0f;
    case SlopeDir::NegX: return -90.0f;
    }
    return 0.0f;
}

namespace {

void resolve_ramps(glm::vec3& pos,
                   glm::vec3& vel,
                   const glm::vec3& halfExtents,
                   const std::vector<RampCollider>& ramps,
                   bool& grounded) {
    for (const RampCollider& r : ramps) {
        if (pos.x + halfExtents.x <= r.min.x || pos.x - halfExtents.x >= r.max.x ||
            pos.z + halfExtents.z <= r.min.z || pos.z - halfExtents.z >= r.max.z) {
            continue;
        }

        const float surfY = r.surface_y(pos.x, pos.z);
        const float feetY = pos.y - halfExtents.y;
        const float headY = pos.y + halfExtents.y;

        if (headY <= r.min.y || feetY >= r.max.y + 0.1f) {
            continue;
        }

        // If feet are near or slightly below the sloped surface, ride smoothly up/down it
        if (feetY <= surfY + 0.08f && feetY >= surfY - 0.65f && vel.y <= 3.5f) {
            pos.y = surfY + halfExtents.y;
            if (vel.y < 0.0f) vel.y = 0.0f;
            grounded = true;
        } else if (feetY < surfY - 0.65f) {
            // Hitting the tall side or back wall of the ramp from outside
            const float penX1 = (pos.x + halfExtents.x) - r.min.x;
            const float penX2 = r.max.x - (pos.x - halfExtents.x);
            const float penZ1 = (pos.z + halfExtents.z) - r.min.z;
            const float penZ2 = r.max.z - (pos.z - halfExtents.z);
            const float minPen = std::min({penX1, penX2, penZ1, penZ2});
            if (minPen == penX1) { pos.x = r.min.x - halfExtents.x - 0.001f; vel.x = 0.0f; }
            else if (minPen == penX2) { pos.x = r.max.x + halfExtents.x + 0.001f; vel.x = 0.0f; }
            else if (minPen == penZ1) { pos.z = r.min.z - halfExtents.z - 0.001f; vel.z = 0.0f; }
            else { pos.z = r.max.z + halfExtents.z + 0.001f; vel.z = 0.0f; }
        }
    }
}

} // namespace

CollisionResult resolve_character_movement(const glm::vec3& pos,
                                           const glm::vec3& halfExtents,
                                           const glm::vec3& velocity,
                                           float dt,
                                           const std::vector<AABB>& staticBoxes,
                                           const std::vector<RampCollider>& ramps,
                                           const std::vector<MovingPlatformState>& platforms,
                                           std::vector<RigidProp>& props) {
    CollisionResult res;
    res.position = pos;
    res.velocity = velocity;
    res.grounded = false;
    res.standingPlatformIndex = -1;

    const glm::vec3 delta = velocity * dt;
    constexpr float kSkin = 0.001f;

    auto resolve_x_against = [&](const AABB& box) {
        const AABB charBox = AABB::from_center_extents(res.position, halfExtents);
        if (charBox.intersects(box)) {
            if (delta.x > 0.0f) {
                res.position.x = box.min.x - halfExtents.x - kSkin;
            } else if (delta.x < 0.0f) {
                res.position.x = box.max.x + halfExtents.x + kSkin;
            } else {
                const float pushL = box.min.x - (res.position.x + halfExtents.x);
                const float pushR = box.max.x - (res.position.x - halfExtents.x);
                res.position.x += (std::abs(pushL) < std::abs(pushR)) ? (pushL - kSkin) : (pushR + kSkin);
            }
            res.velocity.x = 0.0f;
        }
    };

    auto resolve_z_against = [&](const AABB& box) {
        const AABB charBox = AABB::from_center_extents(res.position, halfExtents);
        if (charBox.intersects(box)) {
            if (delta.z > 0.0f) {
                res.position.z = box.min.z - halfExtents.z - kSkin;
            } else if (delta.z < 0.0f) {
                res.position.z = box.max.z + halfExtents.z + kSkin;
            } else {
                const float pushF = box.min.z - (res.position.z + halfExtents.z);
                const float pushB = box.max.z - (res.position.z - halfExtents.z);
                res.position.z += (std::abs(pushF) < std::abs(pushB)) ? (pushF - kSkin) : (pushB + kSkin);
            }
            res.velocity.z = 0.0f;
        }
    };

    // X axis
    res.position.x += delta.x;
    for (const AABB& box : staticBoxes) resolve_x_against(box);
    for (const auto& p : platforms) resolve_x_against(p.box);

    // Z axis
    res.position.z += delta.z;
    for (const AABB& box : staticBoxes) resolve_z_against(box);
    for (const auto& p : platforms) resolve_z_against(p.box);

    // Pushable RigidProps on XZ (and standable on Y)
    for (RigidProp& prop : props) {
        if (!prop.active) continue;
        const AABB pBox = prop.aabb();
        const AABB cBox = AABB::from_center_extents(res.position, halfExtents);
        if (cBox.intersects(pBox)) {
            const float playerFeet = res.position.y - halfExtents.y;
            if (playerFeet < pBox.max.y - 0.25f) {
                glm::vec2 pushDir(prop.position.x - res.position.x, prop.position.z - res.position.z);
                const float len = glm::length(pushDir);
                if (len > 0.001f) {
                    pushDir /= len;
                    const float pushFactor = 1.0f / std::max(prop.mass, 0.5f);
                    prop.velocity.x += pushDir.x * 4.5f * pushFactor * dt * 20.0f;
                    prop.velocity.z += pushDir.y * 4.5f * pushFactor * dt * 20.0f;
                }
            }
        }
    }

    // Y axis
    res.position.y += delta.y;
    auto resolve_y_against = [&](const AABB& box, int platformIdx) {
        const AABB charBox = AABB::from_center_extents(res.position, halfExtents);
        if (charBox.intersects(box)) {
            if (delta.y > 0.0f) {
                res.position.y = box.min.y - halfExtents.y - kSkin;
                res.velocity.y = 0.0f;
            } else if (delta.y <= 0.0f) {
                res.position.y = box.max.y + halfExtents.y + kSkin;
                res.velocity.y = 0.0f;
                res.grounded = true;
                if (platformIdx >= 0) {
                    res.standingPlatformIndex = platformIdx;
                }
            }
        }
    };

    for (const AABB& box : staticBoxes) resolve_y_against(box, -1);
    for (size_t i = 0; i < platforms.size(); ++i) {
        resolve_y_against(platforms[i].box, static_cast<int>(i));
    }
    for (const RigidProp& prop : props) {
        if (prop.active) {
            resolve_y_against(prop.aabb(), -1);
        }
    }

    // Ramps (allow smooth slope walking)
    resolve_ramps(res.position, res.velocity, halfExtents, ramps, res.grounded);

    return res;
}

void step_rigid_props(std::vector<RigidProp>& props,
                      float dt,
                      const std::vector<AABB>& staticBoxes,
                      const std::vector<RampCollider>& ramps,
                      const std::vector<MovingPlatformState>& platforms) {
    constexpr float kSkin = 0.001f;

    for (RigidProp& p : props) {
        if (!p.active) continue;

        p.hitFlash = std::max(0.0f, p.hitFlash - dt * 5.0f);
        p.velocity.y -= 22.0f * dt;
        p.grounded = false;

        // X step
        p.position.x += p.velocity.x * dt;
        auto check_x = [&](const AABB& b) {
            if (p.aabb().intersects(b)) {
                if (p.velocity.x > 0.0f) p.position.x = b.min.x - p.halfExtents.x - kSkin;
                else if (p.velocity.x < 0.0f) p.position.x = b.max.x + p.halfExtents.x + kSkin;
                p.velocity.x = -p.velocity.x * p.restitution;
            }
        };
        for (const AABB& b : staticBoxes) check_x(b);
        for (const auto& pl : platforms) check_x(pl.box);

        // Z step
        p.position.z += p.velocity.z * dt;
        auto check_z = [&](const AABB& b) {
            if (p.aabb().intersects(b)) {
                if (p.velocity.z > 0.0f) p.position.z = b.min.z - p.halfExtents.z - kSkin;
                else if (p.velocity.z < 0.0f) p.position.z = b.max.z + p.halfExtents.z + kSkin;
                p.velocity.z = -p.velocity.z * p.restitution;
            }
        };
        for (const AABB& b : staticBoxes) check_z(b);
        for (const auto& pl : platforms) check_z(pl.box);

        // Y step
        p.position.y += p.velocity.y * dt;
        auto check_y = [&](const AABB& b) {
            if (p.aabb().intersects(b)) {
                if (p.velocity.y > 0.0f) {
                    p.position.y = b.min.y - p.halfExtents.y - kSkin;
                    p.velocity.y = -p.velocity.y * p.restitution;
                } else {
                    p.position.y = b.max.y + p.halfExtents.y + kSkin;
                    if (std::abs(p.velocity.y) > 2.2f) {
                        p.velocity.y = -p.velocity.y * p.restitution;
                    } else {
                        p.velocity.y = 0.0f;
                    }
                    p.grounded = true;
                }
            }
        };
        for (const AABB& b : staticBoxes) check_y(b);
        for (const auto& pl : platforms) check_y(pl.box);

        resolve_ramps(p.position, p.velocity, p.halfExtents, ramps, p.grounded);

        // Friction & spin decay
        const float horizDamp = p.grounded ? std::exp(-7.0f * dt) : std::exp(-0.8f * dt);
        p.velocity.x *= horizDamp;
        p.velocity.z *= horizDamp;

        p.rotationDeg += p.angularVel * dt;
        p.angularVel *= p.grounded ? std::exp(-8.0f * dt) : std::exp(-1.5f * dt);
        if (p.grounded) {
            // Settle tilt toward upright on ground
            p.rotationDeg.x *= std::exp(-6.0f * dt);
            p.rotationDeg.z *= std::exp(-6.0f * dt);
        }
    }

    // Simple pairwise prop separation
    for (size_t i = 0; i < props.size(); ++i) {
        if (!props[i].active) continue;
        for (size_t j = i + 1; j < props.size(); ++j) {
            if (!props[j].active) continue;
            const AABB a = props[i].aabb();
            const AABB b = props[j].aabb();
            if (!a.intersects(b)) continue;

            const float ox = std::min(a.max.x, b.max.x) - std::max(a.min.x, b.min.x);
            const float oy = std::min(a.max.y, b.max.y) - std::max(a.min.y, b.min.y);
            const float oz = std::min(a.max.z, b.max.z) - std::max(a.min.z, b.min.z);

            if (oy <= ox && oy <= oz) {
                const float dir = (props[i].position.y >= props[j].position.y) ? 1.0f : -1.0f;
                props[i].position.y += dir * oy * 0.5f;
                props[j].position.y -= dir * oy * 0.5f;
                if (dir > 0.0f && props[i].velocity.y < 0.0f) {
                    props[i].velocity.y = 0.0f;
                    props[i].grounded = true;
                }
            } else if (ox <= oz) {
                const float dir = (props[i].position.x >= props[j].position.x) ? 1.0f : -1.0f;
                props[i].position.x += dir * ox * 0.5f;
                props[j].position.x -= dir * ox * 0.5f;
                std::swap(props[i].velocity.x, props[j].velocity.x);
            } else {
                const float dir = (props[i].position.z >= props[j].position.z) ? 1.0f : -1.0f;
                props[i].position.z += dir * oz * 0.5f;
                props[j].position.z -= dir * oz * 0.5f;
                std::swap(props[i].velocity.z, props[j].velocity.z);
            }
        }
    }
}

bool raycast_aabb_detail(const glm::vec3& origin,
                         const glm::vec3& dir,
                         float maxDist,
                         const AABB& box,
                         float& outDist,
                         glm::vec3& outNormal) {
    float tmin = 0.0f;
    float tmax = maxDist;
    glm::vec3 hitNormal(0.0f, 1.0f, 0.0f);

    for (int axis = 0; axis < 3; ++axis) {
        const float o = origin[axis];
        const float d = dir[axis];
        if (std::abs(d) < 1e-6f) {
            if (o < box.min[axis] || o > box.max[axis]) {
                return false;
            }
        } else {
            const float invD = 1.0f / d;
            float t1 = (box.min[axis] - o) * invD;
            float t2 = (box.max[axis] - o) * invD;
            glm::vec3 n(0.0f);
            n[axis] = (invD < 0.0f) ? 1.0f : -1.0f;
            if (t1 > t2) {
                std::swap(t1, t2);
                n[axis] = -n[axis];
            }
            if (t1 > tmin) {
                tmin = t1;
                hitNormal = n;
            }
            tmax = std::min(tmax, t2);
            if (tmin > tmax) {
                return false;
            }
        }
    }

    if (tmin >= 0.0f && tmin < maxDist) {
        outDist = tmin;
        outNormal = hitNormal;
        return true;
    }
    return false;
}

float raycast_aabbs(const glm::vec3& origin,
                    const glm::vec3& dir,
                    float maxDist,
                    const std::vector<AABB>& worldBoxes) {
    float closest = maxDist;
    glm::vec3 dummyN;
    for (const AABB& box : worldBoxes) {
        float d = closest;
        if (raycast_aabb_detail(origin, dir, closest, box, d, dummyN)) {
            closest = d;
        }
    }
    return closest;
}
