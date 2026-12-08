#include "scene/Camera.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace solar {

Camera::Camera(const glm::vec3& startPosition) : m_position(startPosition) {
    updateCameraVectors();
    if (m_mode == CameraMode::Orbit) {
        m_position = m_orbitTarget - m_front * m_orbitDistance;
    }
}

float Camera::maxOrbitZoom() const {
    return (m_scaleMode == ScaleMode::Friendly)
        ? Config::kMaxOrbitZoomFriendly
        : Config::kMaxOrbitZoomLessCompressed;
}

float Camera::maxFlyDistance() const {
    return (m_scaleMode == ScaleMode::Friendly)
        ? Config::kMaxFlyDistanceFriendly
        : Config::kMaxFlyDistanceLessCompressed;
}

void Camera::update(float dt, const InputState& input) {
    // Clamp per-frame mouse spikes so focus transitions never whip the view,
    // and combine with predictable arrow-key rotation.
    const float clampedX = std::clamp(input.mouseDeltaX, -40.0f, 40.0f);
    const float clampedY = std::clamp(input.mouseDeltaY, -40.0f, 40.0f);

    float yawDelta = clampedX * m_mouseSensitivity;
    float pitchDelta = clampedY * m_mouseSensitivity;

    const float keyTurnSpeed = 65.0f * dt;
    if (input.lookLeft)  yawDelta -= keyTurnSpeed;
    if (input.lookRight) yawDelta += keyTurnSpeed;
    if (input.lookUp)    pitchDelta += keyTurnSpeed;
    if (input.lookDown)  pitchDelta -= keyTurnSpeed;

    m_yawDegrees += yawDelta;
    // Clamp pitch away from +/-90 deg to prevent gimbal-lock flip in lookAt.
    m_pitchDegrees = std::clamp(m_pitchDegrees + pitchDelta, -85.0f, 85.0f);
    updateCameraVectors();

    float zoomInput = input.scrollDeltaY;
    if (input.zoomIn)  zoomInput += 2.0f * dt * 8.0f;
    if (input.zoomOut) zoomInput -= 2.0f * dt * 8.0f;

    if (m_mode == CameraMode::Fly) {
        const float speed = m_moveSpeed * (input.boost ? 3.0f : 1.0f) * dt;
        if (input.forward)  m_position += m_front * speed;
        if (input.backward) m_position -= m_front * speed;
        if (input.right)    m_position += m_right * speed;
        if (input.left)     m_position -= m_right * speed;
        if (input.up)       m_position += m_worldUp * speed;
        if (input.down)     m_position -= m_worldUp * speed;

        // Keep Fly camera within scene bounds so the user never gets lost in empty space.
        const float maxDist = maxFlyDistance();
        const float distFromOrigin = glm::length(m_position);
        if (distFromOrigin > maxDist && distFromOrigin > 0.001f) {
            m_position = (m_position / distFromOrigin) * maxDist;
        }

        // Scroll/+/- adjusts field-of-view zoom in Fly mode within [kMinFovDegrees, kMaxFovDegrees].
        if (zoomInput != 0.0f) {
            m_fovDegrees = std::clamp(
                m_fovDegrees - zoomInput * 2.5f,
                Config::kMinFovDegrees,
                Config::kMaxFovDegrees);
        }
    } else {
        // In Orbit mode, W/S also zoom in/out for convenient one-handed navigation.
        if (input.forward)  zoomInput += 2.0f * dt * 6.0f;
        if (input.backward) zoomInput -= 2.0f * dt * 6.0f;

        const float minZoom = std::max(m_focusedBodyRadius * 1.8f, Config::kMinOrbitZoom);
        const float maxZoom = maxOrbitZoom();

        if (zoomInput != 0.0f) {
            m_desiredOrbitDistance = std::clamp(
                m_desiredOrbitDistance * std::pow(0.88f, zoomInput),
                minZoom,
                maxZoom);
        } else {
            m_desiredOrbitDistance = std::clamp(m_desiredOrbitDistance, minZoom, maxZoom);
        }

        // Exponential damping produces smooth transitions when focusing between bodies.
        const float t = 1.0f - std::exp(-8.0f * dt);
        m_orbitTarget = glm::mix(m_orbitTarget, m_desiredOrbitTarget, t);
        m_orbitDistance = glm::mix(m_orbitDistance, m_desiredOrbitDistance, t);
        m_position = m_orbitTarget - m_front * m_orbitDistance;
    }
}

void Camera::focusOn(const glm::vec3& targetPosition, float bodyRadius) {
    m_focusedBodyRadius = bodyRadius;
    m_desiredOrbitTarget = targetPosition;
    const float minZoom = std::max(bodyRadius * 1.8f, Config::kMinOrbitZoom);
    const float maxZoom = maxOrbitZoom();
    m_desiredOrbitDistance = std::clamp(std::max(bodyRadius * 4.5f, 3.0f), minZoom, maxZoom);
    m_mode = CameraMode::Orbit;
}

void Camera::setOrbitTarget(const glm::vec3& targetPosition) {
    m_desiredOrbitTarget = targetPosition;
}

void Camera::resetOverview() {
    m_mode = CameraMode::Orbit;
    m_yawDegrees = -90.0f;
    m_pitchDegrees = -24.0f;
    m_fovDegrees = 45.0f;
    m_focusedBodyRadius = 3.5f;
    m_desiredOrbitTarget = glm::vec3(0.0f);
    const float scaleFactor = (m_scaleMode == ScaleMode::Friendly) ? 1.0f : 2.2f;
    m_desiredOrbitDistance = Config::kDefaultOverviewDistance * scaleFactor;
    updateCameraVectors();
}

void Camera::setMode(CameraMode mode) {
    m_mode = mode;
}

void Camera::toggleMode() {
    m_mode = (m_mode == CameraMode::Fly) ? CameraMode::Orbit : CameraMode::Fly;
    if (m_mode == CameraMode::Orbit) {
        m_desiredOrbitDistance = std::clamp(
            glm::length(m_orbitTarget - m_position),
            std::max(m_focusedBodyRadius * 1.8f, Config::kMinOrbitZoom),
            maxOrbitZoom());
        m_orbitDistance = m_desiredOrbitDistance;
    }
}

glm::mat4 Camera::view() const {
    return glm::lookAt(m_position, m_position + m_front, m_up);
}

glm::mat4 Camera::projection(float aspectRatio) const {
    const float safeAspect = aspectRatio > 0.0f ? aspectRatio : 1.0f;
    return glm::perspective(glm::radians(m_fovDegrees), safeAspect,
                            Config::kNearPlane, Config::farPlane(m_scaleMode));
}

void Camera::updateCameraVectors() {
    const float yawRad = glm::radians(m_yawDegrees);
    const float pitchRad = glm::radians(m_pitchDegrees);

    // Spherical-to-Cartesian conversion in right-handed (+Y up, -Z forward at yaw=-90) space.
    glm::vec3 front;
    front.x = std::cos(yawRad) * std::cos(pitchRad);
    front.y = std::sin(pitchRad);
    front.z = std::sin(yawRad) * std::cos(pitchRad);

    m_front = glm::normalize(front);
    m_right = glm::normalize(glm::cross(m_front, m_worldUp));
    m_up = glm::normalize(glm::cross(m_right, m_front));
}

} // namespace solar
