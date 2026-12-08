#include "scene/SolarSystem.h"

namespace solar {

SolarSystem::SolarSystem()
    : m_bodies(defaultSolarSystemData()) {
    update(0.0);
}

void SolarSystem::update(double elapsedDays) {
    m_transforms = computeHierarchyTransforms(m_bodies, elapsedDays, sizeScale(), distanceScale());
}

void SolarSystem::setScaleMode(ScaleMode mode) {
    m_scaleMode = mode;
}

void SolarSystem::toggleScaleMode() {
    m_scaleMode = (m_scaleMode == ScaleMode::Friendly)
        ? ScaleMode::LessCompressed
        : ScaleMode::Friendly;
}

float SolarSystem::sizeScale() const {
    return (m_scaleMode == ScaleMode::Friendly) ? 1.0f : 0.7f;
}

float SolarSystem::distanceScale() const {
    return (m_scaleMode == ScaleMode::Friendly) ? 1.0f : 2.5f;
}

} // namespace solar
