#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <vector>

struct AABB;

enum class CameraMode {
    FirstPerson,
    ThirdPerson
};

/// Dual First-Person / Third-Person orbit camera with smooth distance spring & wall clamping.
class Camera {
public:
    void set_mode(CameraMode mode) { m_mode = mode; }
    void toggle_mode() {
        m_mode = (m_mode == CameraMode::FirstPerson)
            ? CameraMode::ThirdPerson
            : CameraMode::FirstPerson;
    }
    CameraMode mode() const { return m_mode; }
    bool is_first_person() const { return m_mode == CameraMode::FirstPerson; }

    void add_rotation(float deltaYawDeg, float deltaPitchDeg);
    void update(const glm::vec3& anchorPos,
                float dt,
                const std::vector<AABB>& worldColliders);

    glm::mat4 view_matrix() const;
    glm::mat4 projection_matrix(float aspect, float fovDeg = 70.0f) const;

    glm::vec3 forward_xz() const;
    glm::vec3 right_xz() const;
    glm::vec3 forward_3d() const;

    float yaw_deg() const { return m_yaw; }
    float pitch_deg() const { return m_pitch; }
    const glm::vec3& position() const { return m_position; }

private:
    CameraMode m_mode = CameraMode::ThirdPerson;
    float m_yaw = -90.0f;   // Facing -Z initially
    float m_pitch = -14.0f; // Slight downward angle for 3rd-person overview
    float m_thirdPersonDist = 5.2f;
    float m_currentDist = 5.2f;
    glm::vec3 m_position{0.0f, 2.0f, 5.0f};
    glm::vec3 m_target{0.0f, 1.5f, 0.0f};
};
