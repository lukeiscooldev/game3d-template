#include "scene/camera.hpp"
#include "scene/physics.hpp"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

void Camera::add_rotation(float deltaYawDeg, float deltaPitchDeg) {
    m_yaw += deltaYawDeg;
    m_pitch = std::clamp(m_pitch + deltaPitchDeg, -82.0f, 82.0f);
}

void Camera::set_rotation(float yawDeg, float pitchDeg) {
    m_yaw = yawDeg;
    m_pitch = std::clamp(pitchDeg, -82.0f, 82.0f);
}

glm::vec3 Camera::forward_3d() const {
    const float yawRad = glm::radians(m_yaw);
    const float pitchRad = glm::radians(m_pitch);
    return glm::normalize(glm::vec3(
        std::cos(yawRad) * std::cos(pitchRad),
        std::sin(pitchRad),
        std::sin(yawRad) * std::cos(pitchRad)
    ));
}

glm::vec3 Camera::forward_xz() const {
    const float yawRad = glm::radians(m_yaw);
    return glm::normalize(glm::vec3(std::cos(yawRad), 0.0f, std::sin(yawRad)));
}

glm::vec3 Camera::right_xz() const {
    return glm::normalize(glm::cross(forward_xz(), glm::vec3(0.0f, 1.0f, 0.0f)));
}

void Camera::update(const glm::vec3& anchorPos,
                    float dt,
                    const std::vector<AABB>& worldColliders) {
    const float desiredDist = (m_mode == CameraMode::FirstPerson) ? 0.0f : m_thirdPersonDist;
    const float blend = 1.0f - std::exp(-14.0f * dt);
    m_currentDist += (desiredDist - m_currentDist) * blend;

    const glm::vec3 lookDir = forward_3d();

    if (m_currentDist < 0.05f) {
        m_position = anchorPos;
        m_target = anchorPos + lookDir;
    } else {
        // Slight over-the-shoulder GTA-style offset in 3rd-person
        const glm::vec3 pivot = anchorPos + right_xz() * 0.45f + glm::vec3(0.0f, 0.15f, 0.0f);
        const glm::vec3 backDir = -lookDir;
        const float hitDist = raycast_aabbs(pivot, backDir, m_currentDist, worldColliders);
        const float safeDist = std::max(0.45f, hitDist - 0.25f);
        m_position = pivot + backDir * std::min(m_currentDist, safeDist);
        m_target = pivot + lookDir * 6.0f;
    }
}

void Camera::update_menu_orbit(const glm::vec3& center, float elapsed, float radius, float height) {
    const float angle = elapsed * 0.18f;
    m_position = center + glm::vec3(std::cos(angle) * radius, height, std::sin(angle) * radius);
    m_target = center + glm::vec3(0.0f, 2.0f, 0.0f);
}

glm::mat4 Camera::view_matrix() const {
    return glm::lookAt(m_position, m_target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::projection_matrix(float aspect, float fovDeg) const {
    return glm::perspective(glm::radians(fovDeg), std::max(aspect, 0.01f), 0.1f, 240.0f);
}
