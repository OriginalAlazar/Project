#include "scene/Planet.h"
#include "util/SimClock.h"
#include "util/SphereGenerator.h"

#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <iostream>
#include <vector>

/**
 * Headless CTest suite verifying CPU-side geometry, simulation clock,
 * and hierarchical transform invariants without requiring an OpenGL context.
 */
namespace {

int gFailures = 0;

/** Records a failure message if `cond` evaluates to false. */
void expectTrue(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << "\n";
        ++gFailures;
    }
}

/** Validates SphereGenerator counts, normals, tangents, UV seams, and CCW outward winding. */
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
        const float tanLen = glm::length(v.tangent);
        expectTrue(std::abs(posLen - 1.0f) < 1e-4f, "Sphere position lies on unit sphere");
        expectTrue(std::abs(normLen - 1.0f) < 1e-4f, "Sphere normal is unit length");
        expectTrue(std::abs(tanLen - 1.0f) < 1e-4f, "Sphere tangent is unit length");
        expectTrue(std::abs(glm::dot(v.normal, v.tangent)) < 1e-4f,
                   "Sphere tangent is orthogonal to normal");
        expectTrue(glm::dot(v.position, v.normal) > 0.999f, "Sphere normal points outward");
        expectTrue(v.uv.x >= 0.0f && v.uv.x <= 1.0f && v.uv.y >= 0.0f && v.uv.y <= 1.0f,
                   "Sphere UVs stay within [0, 1]");
    }

    // Verify duplicated seam vertices share identical 3D positions with u = 0 and u = 1
    const int stride = slices + 1;
    for (int i = 0; i <= stacks; ++i) {
        const auto& vStart = sphere.vertices[static_cast<size_t>(i * stride)];
        const auto& vEnd = sphere.vertices[static_cast<size_t>(i * stride + slices)];
        expectTrue(glm::length(vStart.position - vEnd.position) < 1e-5f,
                   "Sphere seam vertices share identical 3D positions");
        expectTrue(std::abs(vStart.uv.x - 0.0f) < 1e-5f && std::abs(vEnd.uv.x - 1.0f) < 1e-5f,
                   "Sphere seam UVs wrap cleanly from 0 to 1");
    }

    // Verify outward CCW triangle winding on non-degenerate triangles
    for (size_t t = 0; t + 2 < sphere.indices.size(); t += 3) {
        const unsigned int i0 = sphere.indices[t];
        const unsigned int i1 = sphere.indices[t + 1];
        const unsigned int i2 = sphere.indices[t + 2];
        expectTrue(i0 < sphere.vertices.size() && i1 < sphere.vertices.size() && i2 < sphere.vertices.size(),
                   "Sphere indices are in bounds");
        const glm::vec3 p0 = sphere.vertices[i0].position;
        const glm::vec3 p1 = sphere.vertices[i1].position;
        const glm::vec3 p2 = sphere.vertices[i2].position;
        const glm::vec3 faceNormal = glm::cross(p1 - p0, p2 - p0);
        const glm::vec3 centroid = (p0 + p1 + p2) / 3.0f;
        expectTrue(glm::dot(faceNormal, centroid) > 0.0f,
                   "Sphere triangle winding faces outward");
    }
}

/** Validates SimClock advancement, pause/resume, time reversal, speed clamping, and reset. */
void testSimClock() {
    solar::SimClock clock(10.0);
    clock.update(2.0);
    expectTrue(std::abs(clock.elapsedDays() - 20.0) < 1e-6, "SimClock advances linearly");

    clock.update(-1.0);
    expectTrue(std::abs(clock.elapsedDays() - 20.0) < 1e-6, "SimClock ignores non-positive dt");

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

    clock.setDaysPerSecond(100000.0);
    expectTrue(clock.daysPerSecond() <= 10000.0, "SimClock clamps upper speed");
    clock.setDaysPerSecond(0.0001);
    expectTrue(clock.daysPerSecond() >= 0.05, "SimClock clamps lower speed");

    clock.reset();
    expectTrue(clock.elapsedDays() == 0.0 && !clock.isPaused() && !clock.isReversed(),
               "SimClock reset restores defaults");
}

/** Validates that children orbit parent worldPosition without inheriting parent spin or scale. */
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

    // Verify LessCompressed scaling separates distance scale and size scale cleanly
    const auto wideTransforms = solar::computeHierarchyTransforms(bodies, 90.0, 0.7f, 2.5f);
    expectTrue(glm::length(wideTransforms[1].worldPosition - glm::vec3(0.0f, 0.0f, -25.0f)) < 1e-3f,
               "LessCompressed distanceScale scales Earth orbit radius");
    const glm::vec3 wideMoonCol0(wideTransforms[2].modelMatrix[0]);
    expectTrue(std::abs(glm::length(wideMoonCol0) - 0.35f) < 1e-4f,
               "LessCompressed sizeScale scales Moon radius independently");
}

/** Validates ordering, clearance across scale modes, and retrograde orbits in defaultSolarSystemData(). */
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
                       "Child orbit clears parent surface in Friendly mode");
            expectTrue(b.orbitRadius * 2.5f > (parent.radius + b.radius) * 0.7f,
                       "Child orbit clears parent surface in LessCompressed mode");
        }
    }

    // Verify retrograde moon Triton orbits with positive +Z at quarter period
    const auto t = solar::computeHierarchyTransforms(bodies, 1.47);
    const glm::vec3 neptunePos = t[8].worldPosition;
    const glm::vec3 tritonOffset = t[16].worldPosition - neptunePos;
    expectTrue(tritonOffset.z > 0.0f, "Retrograde moon Triton moves in opposite orbit direction");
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
