#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace solar {

/**
 * Data-only description of a celestial body (Section 5 contract).
 * Distances/radii are in friendly scene units; periods are in Earth days;
 * axialTilt is in radians.
 */
struct PlanetData {
    std::string name;
    float radius = 1.0f;
    float orbitRadius = 0.0f;
    float orbitPeriod = 0.0f; // Earth days (0 = stationary)
    float spinPeriod = 0.0f;  // Earth days (negative = retrograde spin)
    float axialTilt = 0.0f;   // Radians
    int parentIndex = -1;     // -1 = root (Sun), 0 = Sun, 3 = Earth, etc.

    std::string diffusePath;
    std::string specularPath;
    std::string nightPath;
    std::string cloudsPath;
    std::string normalPath;
};

struct BodyTransform {
    glm::vec3 worldPosition{0.0f};
    glm::mat4 modelMatrix{1.0f};
};

/**
 * Computes world positions and model matrices for an ordered body list
 * (parents must precede children).
 *
 * Hierarchy rule: a body's world position = parent's world position + own XZ orbit.
 * Axial tilt, spin, and radius scale apply ONLY to the body's own modelMatrix and
 * are never inherited by children (e.g., Moon does not inherit Earth's spin or scale).
 */
std::vector<BodyTransform> computeHierarchyTransforms(
    const std::vector<PlanetData>& bodies,
    double elapsedDays,
    float sizeScale = 1.0f,
    float distanceScale = 1.0f);

/**
 * Returns the default Solar System table (Sun, 8 planets, Moon).
 */
std::vector<PlanetData> defaultSolarSystemData();

} // namespace solar
