#include "scene/SolarSystem.h"

namespace solar {

SolarSystem::SolarSystem()
    : m_bodies(defaultSolarSystemData()) {
    update(0.0);
}

void SolarSystem::update(double elapsedDays) {
    const float sizeScale = (m_scaleMode == ScaleMode::Friendly) ? 1.0f : 0.7f;
    const float distScale = (m_scaleMode == ScaleMode::Friendly) ? 1.0f : 2.5f;
    m_transforms = computeHierarchyTransforms(m_bodies, elapsedDays, sizeScale, distScale);
}

void SolarSystem::setScaleMode(ScaleMode mode) {
    m_scaleMode = mode;
}

} // namespace solar
