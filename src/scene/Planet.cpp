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
    // Visually friendly baseline radii and orbit distances (angles in radians, periods in Earth days).
    // Parents precede children: 0 = Sun, 1..8 = Mercury..Neptune, 9..16 = major moons.
    return {
        {"Sun",      3.50f,  0.0f,     0.0f,    25.4f,  glm::radians(7.25f),  -1, "textures/sun.jpg",      "", "", "", ""},
        {"Mercury",  0.38f,  9.5f,    88.0f,    58.6f,  glm::radians(0.03f),   0, "textures/mercury.jpg",  "", "", "", ""},
        {"Venus",    0.62f, 14.5f,   224.7f,  -243.0f,  glm::radians(177.4f),  0, "textures/venus.jpg",    "", "", "", ""},
        {"Earth",    0.70f, 20.5f,   365.25f,    1.0f,  glm::radians(23.44f),  0, "textures/earth_day.jpg", "textures/earth_specular.jpg", "textures/earth_night.jpg", "textures/earth_clouds.png", ""},
        {"Mars",     0.48f, 27.5f,   687.0f,     1.03f, glm::radians(25.19f),  0, "textures/mars.jpg",     "", "", "", ""},
        {"Jupiter",  1.65f, 42.0f,  4332.6f,     0.41f, glm::radians(3.13f),   0, "textures/jupiter.jpg",  "", "", "", ""},
        {"Saturn",   1.40f, 56.0f, 10759.2f,     0.45f, glm::radians(26.73f),  0, "textures/saturn.jpg",   "", "", "", ""},
        {"Uranus",   0.95f, 70.0f, 30688.5f,    -0.72f, glm::radians(97.77f),  0, "textures/uranus.jpg",   "", "", "", ""},
        {"Neptune",  0.92f, 84.0f, 60182.0f,     0.67f, glm::radians(28.32f),  0, "textures/neptune.jpg",  "", "", "", ""},

        // Major moons (Mercury & Venus have none; indices keep 1..8 mapped to planets, 9 to Earth's Moon)
        {"Moon",     0.19f,  2.0f,    27.3f,    27.3f,  glm::radians(6.68f),   3, "textures/moon.jpg",     "", "", "", ""},
        {"Phobos",   0.11f,  1.25f,    3.5f,     3.5f,  0.0f,                  4, "textures/phobos.jpg",   "", "", "", ""},
        {"Io",       0.22f,  2.80f,    3.6f,     3.6f,  0.0f,                  5, "textures/io.jpg",       "", "", "", ""},
        {"Europa",   0.19f,  3.60f,    7.1f,     7.1f,  0.0f,                  5, "textures/europa.jpg",   "", "", "", ""},
        {"Ganymede", 0.28f,  4.60f,   14.3f,    14.3f,  0.0f,                  5, "textures/ganymede.jpg", "", "", "", ""},
        {"Titan",    0.27f,  3.60f,   15.95f,   15.95f, 0.0f,                  6, "textures/titan.jpg",    "", "", "", ""},
        {"Titania",  0.16f,  2.20f,    8.71f,    8.71f, 0.0f,                  7, "textures/titania.jpg",  "", "", "", ""},
        {"Triton",   0.21f,  2.30f,   -5.88f,   -5.88f, 0.0f,                  8, "textures/triton.jpg",   "", "", "", ""}
    };
}

} // namespace solar
