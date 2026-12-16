#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <vector>

struct AABB;

enum class CameraMode {
    FirstPerson,
    ThirdPerson
};

/// Dual First-Person / Third-Person orbit camera with menu orbit and wall clamping.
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
    void set_rotation(float yawDeg, float pitchDeg);

    void update(const glm::vec3& anchorPos,
                float dt,
                const std::vector<AABB>& worldColliders);

    void update_menu_orbit(const glm::vec3& center, float elapsed, float radius, float height);

    glm::mat4 view_matrix() const;
    glm::mat4 projection_matrix(float aspect, float fovDeg = 72.0f) const;

    glm::vec3 forward_xz() const;
    glm::vec3 right_xz() const;
    glm::vec3 forward_3d() const;

    float yaw_deg() const { return m_yaw; }
    float pitch_deg() const { return m_pitch; }
    const glm::vec3& position() const { return m_position; }

private:
    CameraMode m_mode = CameraMode::ThirdPerson;
    float m_yaw = -90.0f;
    float m_pitch = -10.0f;
    float m_thirdPersonDist = 4.9f;
    float m_currentDist = 4.9f;
    glm::vec3 m_position{0.0f, 2.0f, 5.0f};
    glm::vec3 m_target{0.0f, 1.5f, 0.0f};
};
