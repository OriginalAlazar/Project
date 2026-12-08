#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace solar {

/**
 * Data-only description of a celestial body (Section 5 contract).
 * Distances and radii are in friendly scene units; periods are in Earth days;
 * axialTilt is in radians.
 */
struct PlanetData {
    std::string name;         ///< Display label and fallback color key
    float radius = 1.0f;      ///< Body radius in friendly scene units
    float orbitRadius = 0.0f; ///< Circular XZ orbit radius around parent body
    float orbitPeriod = 0.0f; ///< Orbital period in Earth days (negative = retrograde, 0 = static)
    float spinPeriod = 0.0f;  ///< Axial rotation period in Earth days (negative = retrograde)
    float axialTilt = 0.0f;   ///< Obliquity around +Z in radians
    int parentIndex = -1;     ///< Index of parent in body list (-1 = root, 0 = Sun, 3 = Earth, ...)

    std::string diffusePath;  ///< Asset-relative path to sRGB albedo map
    std::string specularPath; ///< Asset-relative path to linear specular mask
    std::string nightPath;    ///< Asset-relative path to sRGB night-side city lights map
    std::string cloudsPath;   ///< Asset-relative path to linear alpha cloud map
    std::string normalPath;   ///< Asset-relative path to linear tangent-space normal map (reserved)
};

/**
 * Computed world-space placement and final object-to-world model matrix for one body.
 */
struct BodyTransform {
    glm::vec3 worldPosition{0.0f}; ///< World-space center inherited by child orbits
    glm::mat4 modelMatrix{1.0f};   ///< Full T * R_tilt * R_spin * S transform for this body's mesh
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
 * Returns the ordered 17-body Solar System table:
 * 0: Sun, 1..8: Mercury..Neptune, 9..16: major moons (Moon, Phobos, Io, Europa,
 * Ganymede, Titan, Titania, Triton).
 */
std::vector<PlanetData> defaultSolarSystemData();

} // namespace solar
