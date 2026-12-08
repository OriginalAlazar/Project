#pragma once

#include "scene/Planet.h"
#include "util/Config.h"
#include <vector>

namespace solar {

/**
 * Manages the solar system body list, per-frame hierarchy transforms,
 * and scale mode switching (Friendly vs. LessCompressed).
 */
class SolarSystem {
public:
    /** Initializes the 17 default celestial bodies and computes transforms at day 0. */
    SolarSystem();

    /** Recomputes all world positions and model matrices for the given simulation time. */
    void update(double elapsedDays);
    /** Explicitly selects ScaleMode::Friendly or ScaleMode::LessCompressed. */
    void setScaleMode(ScaleMode mode);
    /** Returns the currently active scale mode. */
    ScaleMode scaleMode() const { return m_scaleMode; }
    /** Flips between ScaleMode::Friendly and ScaleMode::LessCompressed. */
    void toggleScaleMode();

    /** Returns the active body radius multiplier (1.0 Friendly, 0.7 LessCompressed). */
    float sizeScale() const;
    /** Returns the active orbit radius multiplier (1.0 Friendly, 2.5 LessCompressed). */
    float distanceScale() const;

    /** Read-only access to the ordered celestial body definitions. */
    const std::vector<PlanetData>& bodies() const { return m_bodies; }
    /** Read-only access to the latest per-body world positions and model matrices. */
    const std::vector<BodyTransform>& transforms() const { return m_transforms; }

private:
    std::vector<PlanetData> m_bodies;
    std::vector<BodyTransform> m_transforms;
    ScaleMode m_scaleMode = ScaleMode::Friendly;
};

} // namespace solar
