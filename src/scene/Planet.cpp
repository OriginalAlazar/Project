#include "scene/Planet.h"
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace solar {

std::vector<BodyTransform> computeHierarchyTransforms(
    const std::vector<PlanetData>& bodies,
    double elapsedDays,
    float sizeScale,
    float distanceScale) {

    std::vector<BodyTransform> result(bodies.size());
    const float twoPi = glm::two_pi<float>();

    for (size_t i = 0; i < bodies.size(); ++i) {
        const PlanetData& body = bodies[i];

        glm::vec3 parentPos(0.0f);
        if (body.parentIndex >= 0 && static_cast<size_t>(body.parentIndex) < i) {
            parentPos = result[static_cast<size_t>(body.parentIndex)].worldPosition;
        }

        glm::vec3 orbitOffset(0.0f);
        if (body.orbitRadius > 0.0f) {
            const float orbitAngle = (body.orbitPeriod != 0.0f)
                ? static_cast<float>((elapsedDays / static_cast<double>(body.orbitPeriod)) * twoPi)
                : 0.0f;
            const float r = body.orbitRadius * distanceScale;
            // Orbits lie in the XZ plane, counter-clockwise when viewed from +Y
            orbitOffset = glm::vec3(r * std::cos(orbitAngle), 0.0f, -r * std::sin(orbitAngle));
        }

        const glm::vec3 worldPos = parentPos + orbitOffset;
        result[i].worldPosition = worldPos;

        const float spinAngle = (body.spinPeriod != 0.0f)
            ? static_cast<float>((elapsedDays / static_cast<double>(body.spinPeriod)) * twoPi)
            : 0.0f;

        // Build model matrix: translate -> axial tilt -> spin -> scale.
        // Kept isolated to this body so children never inherit parent tilt, spin, or scale.
        glm::mat4 model(1.0f);
        model = glm::translate(model, worldPos);
        if (body.axialTilt != 0.0f) {
            model = glm::rotate(model, body.axialTilt, glm::vec3(0.0f, 0.0f, 1.0f));
        }
        if (spinAngle != 0.0f) {
            model = glm::rotate(model, spinAngle, glm::vec3(0.0f, 1.0f, 0.0f));
        }
        model = glm::scale(model, glm::vec3(body.radius * sizeScale));
        result[i].modelMatrix = model;
    }

    return result;
}

std::vector<PlanetData> defaultSolarSystemData() {
    // Visually friendly baseline radii and orbit distances (angles in radians, periods in Earth days)
    return {
        {"Sun",     3.20f,  0.0f,     0.0f,    25.4f,  glm::radians(7.25f),  -1, "textures/sun.jpg",     "", "", "", ""},
        {"Mercury", 0.35f,  6.0f,    88.0f,    58.6f,  glm::radians(0.03f),   0, "textures/mercury.jpg", "", "", "", ""},
        {"Venus",   0.60f,  9.0f,   224.7f,  -243.0f,  glm::radians(177.4f),  0, "textures/venus.jpg",   "", "", "", ""},
        {"Earth",   0.65f, 13.0f,   365.25f,    1.0f,  glm::radians(23.44f),  0, "textures/earth_day.jpg", "textures/earth_specular.jpg", "textures/earth_night.jpg", "textures/earth_clouds.png", ""},
        {"Moon",    0.18f,  1.6f,    27.3f,    27.3f,  glm::radians(6.68f),   3, "textures/moon.jpg",    "", "", "", ""},
        {"Mars",    0.45f, 18.0f,   687.0f,     1.03f, glm::radians(25.19f),  0, "textures/mars.jpg",    "", "", "", ""},
        {"Jupiter", 1.60f, 28.0f,  4332.6f,     0.41f, glm::radians(3.13f),   0, "textures/jupiter.jpg", "", "", "", ""},
        {"Saturn",  1.35f, 38.0f, 10759.2f,     0.45f, glm::radians(26.73f),  0, "textures/saturn.jpg",  "", "", "", ""},
        {"Uranus",  0.90f, 47.0f, 30688.5f,    -0.72f, glm::radians(97.77f),  0, "textures/uranus.jpg",  "", "", "", ""},
        {"Neptune", 0.88f, 55.0f, 60182.0f,     0.67f, glm::radians(28.32f),  0, "textures/neptune.jpg", "", "", "", ""}
    };
}

} // namespace solar
