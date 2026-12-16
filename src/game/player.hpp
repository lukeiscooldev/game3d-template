#pragma once

#include <glm/vec3.hpp>

class Camera;
class InputManager;
class Shader;
class World;

/// Player controller with gravity, jumping, AABB collision, and 1st/3rd-person character rendering.
class Player {
public:
    void init(const glm::vec3& spawnPos);
    void reset();

    void handle_look(const InputManager& input, Camera& camera);
    void fixed_update(const InputManager& input, Camera& camera, World& world, float dt);
    void render_third_person(Shader& shader, const World& world) const;

    glm::vec3 eye_position() const;
    const glm::vec3& position() const { return m_position; }
    bool is_grounded() const { return m_grounded; }

private:
    glm::vec3 m_spawnPos{0.0f, 1.0f, 4.0f};
    glm::vec3 m_position{0.0f, 1.0f, 4.0f};
    glm::vec3 m_velocity{0.0f};
    glm::vec3 m_halfExtents{0.35f, 0.90f, 0.35f};

    float m_bodyYawDeg = 180.0f;
    float m_walkPhase = 0.0f;
    float m_moveSpeedRatio = 0.0f;
    bool m_grounded = false;
};
