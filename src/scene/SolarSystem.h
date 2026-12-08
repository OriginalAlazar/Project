#pragma once

#include "scene/Planet.h"
#include "util/Config.h"
#include <vector>

namespace solar {

/**
 * Manages the solar system body list, per-frame hierarchy transforms,
 * and scale mode switching (Week 2+ ownership: Person B).
 */
class SolarSystem {
public:
    SolarSystem();

    void update(double elapsedDays);
    void setScaleMode(ScaleMode mode);
    ScaleMode scaleMode() const { return m_scaleMode; }
    void toggleScaleMode();

    float sizeScale() const;
    float distanceScale() const;

    const std::vector<PlanetData>& bodies() const { return m_bodies; }
    const std::vector<BodyTransform>& transforms() const { return m_transforms; }

private:
    std::vector<PlanetData> m_bodies;
    std::vector<BodyTransform> m_transforms;
    ScaleMode m_scaleMode = ScaleMode::Friendly;
};

} // namespace solar
