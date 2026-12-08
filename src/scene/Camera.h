#pragma once

#include "core/Window.h"
#include "util/Config.h"
#include <glm/glm.hpp>

namespace solar {

enum class CameraMode {
    Fly,
    Orbit
};

/**
 * Dual-mode camera supporting free-fly exploration and smooth orbit/focus
 * around a selected celestial body. Right-handed, +Y up, looks down -Z in view space.
 */
class Camera {
public:
    explicit Camera(const glm::vec3& startPosition = glm::vec3(0.0f, 8.0f, 24.0f));

    void update(float dt, const InputState& input);
    void focusOn(const glm::vec3& targetPosition, float bodyRadius);

    void setMode(CameraMode mode);
    CameraMode mode() const { return m_mode; }
    void toggleMode();

    void setScaleMode(ScaleMode scaleMode) { m_scaleMode = scaleMode; }
    void setPosition(const glm::vec3& pos) { m_position = pos; }

    glm::mat4 view() const;
    glm::mat4 projection(float aspectRatio) const;
    glm::vec3 position() const { return m_position; }
    glm::vec3 front() const { return m_front; }

private:
    void updateCameraVectors();

    CameraMode m_mode = CameraMode::Fly;
    ScaleMode m_scaleMode = ScaleMode::Friendly;

    glm::vec3 m_position{0.0f, 8.0f, 24.0f};
    glm::vec3 m_front{0.0f, 0.0f, -1.0f};
    glm::vec3 m_up{0.0f, 1.0f, 0.0f};
    glm::vec3 m_right{1.0f, 0.0f, 0.0f};
    glm::vec3 m_worldUp{0.0f, 1.0f, 0.0f};

    // Yaw -90 deg faces -Z by default
    float m_yawDegrees = -90.0f;
    float m_pitchDegrees = -15.0f;
    float m_moveSpeed = 12.0f;
    float m_mouseSensitivity = 0.1f;

    // Orbit mode state
    glm::vec3 m_orbitTarget{0.0f};
    glm::vec3 m_desiredOrbitTarget{0.0f};
    float m_orbitDistance = 12.0f;
    float m_desiredOrbitDistance = 12.0f;
};

} // namespace solar
