#include "scene/Camera.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace solar {

Camera::Camera(const glm::vec3& startPosition) : m_position(startPosition) {
    updateCameraVectors();
}

void Camera::update(float dt, const InputState& input) {
    const float yawDelta = input.mouseDeltaX * m_mouseSensitivity;
    const float pitchDelta = input.mouseDeltaY * m_mouseSensitivity;

    m_yawDegrees += yawDelta;
    m_pitchDegrees = std::clamp(m_pitchDegrees + pitchDelta, -89.0f, 89.0f);
    updateCameraVectors();

    if (m_mode == CameraMode::Fly) {
        const float speed = m_moveSpeed * (input.boost ? 3.0f : 1.0f) * dt;
        if (input.forward)  m_position += m_front * speed;
        if (input.backward) m_position -= m_front * speed;
        if (input.right)    m_position += m_right * speed;
        if (input.left)     m_position -= m_right * speed;
        if (input.up)       m_position += m_worldUp * speed;
        if (input.down)     m_position -= m_worldUp * speed;

        if (input.scrollDeltaY != 0.0f) {
            m_moveSpeed = std::clamp(m_moveSpeed * std::pow(1.15f, input.scrollDeltaY), 1.0f, 300.0f);
        }
    } else {
        if (input.scrollDeltaY != 0.0f) {
            m_desiredOrbitDistance = std::clamp(
                m_desiredOrbitDistance * std::pow(0.88f, input.scrollDeltaY), 1.5f, 500.0f);
        }
        const float t = 1.0f - std::exp(-8.0f * dt);
        m_orbitTarget = glm::mix(m_orbitTarget, m_desiredOrbitTarget, t);
        m_orbitDistance = glm::mix(m_orbitDistance, m_desiredOrbitDistance, t);
        m_position = m_orbitTarget - m_front * m_orbitDistance;
    }
}

void Camera::focusOn(const glm::vec3& targetPosition, float bodyRadius) {
    m_desiredOrbitTarget = targetPosition;
    m_desiredOrbitDistance = std::max(bodyRadius * 4.0f, 2.5f);
    m_mode = CameraMode::Orbit;
}

void Camera::setMode(CameraMode mode) {
    m_mode = mode;
}

void Camera::toggleMode() {
    m_mode = (m_mode == CameraMode::Fly) ? CameraMode::Orbit : CameraMode::Fly;
}

glm::mat4 Camera::view() const {
    return glm::lookAt(m_position, m_position + m_front, m_up);
}

glm::mat4 Camera::projection(float aspectRatio) const {
    const float safeAspect = aspectRatio > 0.0f ? aspectRatio : 1.0f;
    return glm::perspective(Config::kFovRadians, safeAspect,
                            Config::kNearPlane, Config::farPlane(m_scaleMode));
}

void Camera::updateCameraVectors() {
    const float yawRad = glm::radians(m_yawDegrees);
    const float pitchRad = glm::radians(m_pitchDegrees);

    glm::vec3 front;
    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);

    m_front = glm::normalize(front);
    m_right = glm::normalize(glm::cross(m_front, m_worldUp));
    m_up = glm::normalize(glm::cross(m_right, m_front));
}

} // namespace solar
