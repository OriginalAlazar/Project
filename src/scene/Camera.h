#pragma once

#include "core/Window.h"
#include "util/Config.h"
#include <glm/glm.hpp>

namespace solar {

/**
 * Selects between bounded free-fly navigation and smooth target-orbiting mode.
 */
enum class CameraMode {
    Fly,   ///< Free 6-DOF WASD+QE camera with clamped distance from origin and FOV zoom.
    Orbit  ///< Spherical orbit centered on a focused celestial body with clamped distance.
};

/**
 * Dual-mode camera supporting bounded free-fly exploration and smooth orbit/focus
 * around a selected celestial body. Right-handed coordinate system, +Y up,
 * looking down -Z in view space.
 */
class Camera {
public:
    /**
     * Constructs the camera and initializes its forward, right, and up basis vectors.
     */
    explicit Camera(const glm::vec3& startPosition = glm::vec3(0.0f, 18.0f, 38.0f));

    /**
     * Applies yaw/pitch rotation (from clamped mouse drag or arrow keys),
     * movement/zoom input, and smooth orbit interpolation over elapsed frame time `dt`.
     */
    void update(float dt, const InputState& input);

    /**
     * Switches to Orbit mode and smoothly frames the target body at a comfortable
     * distance proportional to its radius.
     */
    void focusOn(const glm::vec3& targetPosition, float bodyRadius);

    /**
     * Updates the desired orbit target each frame so the camera tracks moving planets.
     */
    void setOrbitTarget(const glm::vec3& targetPosition);

    /**
     * Resets camera orientation, FOV, and orbit target back to the Sun overview.
     */
    void resetOverview();

    /** Explicitly switches between CameraMode::Fly and CameraMode::Orbit. */
    void setMode(CameraMode mode);
    /** Returns the active camera mode. */
    CameraMode mode() const { return m_mode; }
    /** Toggles between Orbit and Fly modes while preserving valid distance bounds. */
    void toggleMode();

    /** Updates active scale mode so far plane and max zoom bounds adapt dynamically. */
    void setScaleMode(ScaleMode scaleMode) { m_scaleMode = scaleMode; }
    /** Sets the world-space camera position directly. */
    void setPosition(const glm::vec3& pos) { m_position = pos; }

    /** Computes the right-handed view matrix via glm::lookAt. */
    glm::mat4 view() const;
    /** Computes the perspective projection matrix for the given viewport aspect ratio. */
    glm::mat4 projection(float aspectRatio) const;
    /** Returns the camera's current world-space position. */
    glm::vec3 position() const { return m_position; }
    /** Returns the normalized forward look direction vector. */
    glm::vec3 front() const { return m_front; }

private:
    /** Recomputes orthonormal m_front, m_right, and m_up vectors from yaw and pitch. */
    void updateCameraVectors();
    /** Returns maximum allowed orbit distance for the active scale mode. */
    float maxOrbitZoom() const;
    /** Returns maximum allowed distance from origin in Fly mode for the active scale mode. */
    float maxFlyDistance() const;

    CameraMode m_mode = CameraMode::Orbit;
    ScaleMode m_scaleMode = ScaleMode::Friendly;

    glm::vec3 m_position{0.0f, 18.0f, 38.0f};
    glm::vec3 m_front{0.0f, 0.0f, -1.0f};
    glm::vec3 m_up{0.0f, 1.0f, 0.0f};
    glm::vec3 m_right{1.0f, 0.0f, 0.0f};
    glm::vec3 m_worldUp{0.0f, 1.0f, 0.0f};

    // Yaw -90 deg faces -Z by default; gentle sensitivity prevents disorienting spins.
    float m_yawDegrees = -90.0f;
    float m_pitchDegrees = -24.0f;
    float m_fovDegrees = 45.0f;
    float m_moveSpeed = 16.0f;
    float m_mouseSensitivity = 0.035f;

    // Orbit mode state (starts centered on the Sun so the system is always in view).
    glm::vec3 m_orbitTarget{0.0f};
    glm::vec3 m_desiredOrbitTarget{0.0f};
    float m_focusedBodyRadius = 3.2f;
    float m_orbitDistance = Config::kDefaultOverviewDistance;
    float m_desiredOrbitDistance = Config::kDefaultOverviewDistance;
};

} // namespace solar
