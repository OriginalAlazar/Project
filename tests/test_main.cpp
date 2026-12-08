#include "scene/Planet.h"
#include "util/SimClock.h"
#include "util/SphereGenerator.h"

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <iostream>
#include <vector>

namespace {

int gFailures = 0;

void expectTrue(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << "\n";
        ++gFailures;
    }
}

void testSphereGenerator() {
    const int stacks = 16;
    const int slices = 32;
    const solar::SphereData sphere = solar::SphereGenerator::generate(stacks, slices);

    expectTrue(sphere.vertices.size() == static_cast<size_t>((stacks + 1) * (slices + 1)),
               "Sphere vertex count matches (stacks+1)*(slices+1)");
    expectTrue(!sphere.indices.empty() && sphere.indices.size() % 3 == 0,
               "Sphere indices form complete triangles");

    for (const auto& v : sphere.vertices) {
        const float posLen = glm::length(v.position);
        const float normLen = glm::length(v.normal);
        expectTrue(std::abs(posLen - 1.0f) < 1e-4f, "Sphere position lies on unit sphere");
        expectTrue(std::abs(normLen - 1.0f) < 1e-4f, "Sphere normal is unit length");
        expectTrue(glm::dot(v.position, v.normal) > 0.999f, "Sphere normal points outward");
        expectTrue(v.uv.x >= 0.0f && v.uv.x <= 1.0f && v.uv.y >= 0.0f && v.uv.y <= 1.0f,
                   "Sphere UVs stay within [0, 1]");
    }

    for (unsigned int idx : sphere.indices) {
        expectTrue(idx < sphere.vertices.size(), "Sphere index in bounds");
    }
}

void testSimClock() {
    solar::SimClock clock(10.0);
    clock.update(2.0);
    expectTrue(std::abs(clock.elapsedDays() - 20.0) < 1e-6, "SimClock advances linearly");

    clock.pause();
    clock.update(5.0);
    expectTrue(std::abs(clock.elapsedDays() - 20.0) < 1e-6, "SimClock freezes when paused");

    clock.resume();
    clock.reverse();
    clock.update(1.0);
    expectTrue(std::abs(clock.elapsedDays() - 10.0) < 1e-6, "SimClock reverses time");

    clock.speedUp(2.0);
    clock.update(0.5);
    expectTrue(std::abs(clock.elapsedDays() - 0.0) < 1e-6, "SimClock speedUp scales step");
}

void testHierarchyIsolation() {
    // Verify Moon orbits Earth's world position without inheriting Earth's scale or spin
    std::vector<solar::PlanetData> bodies = {
        {"Sun",   3.0f,  0.0f,   0.0f, 25.0f, 0.0f, -1, "", "", "", "", ""},
        {"Earth", 2.0f, 10.0f, 360.0f,  1.0f, 0.5f,  0, "", "", "", "", ""},
        {"Moon",  0.5f,  3.0f,  30.0f, 30.0f, 0.0f,  1, "", "", "", "", ""}
    };

    const auto transforms = solar::computeHierarchyTransforms(bodies, 90.0);
    // At 90/360 days, Earth is at +90 deg -> (0, 0, -10)
    expectTrue(glm::length(transforms[1].worldPosition - glm::vec3(0.0f, 0.0f, -10.0f)) < 1e-3f,
               "Earth orbits to expected XZ quarter-turn position");

    // Moon at 90/30 = 3 full orbits -> (3, 0, 0) relative to Earth -> (3, 0, -10)
    expectTrue(glm::length(transforms[2].worldPosition - glm::vec3(3.0f, 0.0f, -10.0f)) < 1e-3f,
               "Moon orbits around Earth's world position");

    // Moon scale must be its own radius (0.5), NOT Earth's radius * Moon's radius (1.0)
    const glm::vec3 moonCol0(transforms[2].modelMatrix[0]);
    expectTrue(std::abs(glm::length(moonCol0) - 0.5f) < 1e-4f,
               "Moon does not inherit Earth's radius scale");
}

void testDefaultSolarSystemData() {
    const auto bodies = solar::defaultSolarSystemData();
    expectTrue(bodies.size() == 17, "Default solar system has Sun, 8 planets, and 8 major moons");
    for (size_t i = 0; i < bodies.size(); ++i) {
        const auto& b = bodies[i];
        if (b.parentIndex >= 0) {
            expectTrue(static_cast<size_t>(b.parentIndex) < i,
                       "Parent index precedes child body");
            const auto& parent = bodies[static_cast<size_t>(b.parentIndex)];
            expectTrue(b.orbitRadius > parent.radius + b.radius,
                       "Child orbit clears parent surface");
        }
    }
}

} // namespace

int main() {
    testSphereGenerator();
    testSimClock();
    testHierarchyIsolation();
    testDefaultSolarSystemData();

    if (gFailures == 0) {
        std::cout << "All unit tests passed.\n";
        return 0;
    }
    std::cerr << gFailures << " test assertion(s) failed.\n";
    return 1;
}
