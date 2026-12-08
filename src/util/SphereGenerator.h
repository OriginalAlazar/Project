#pragma once

#include <glm/glm.hpp>
#include <vector>

namespace solar {

/**
 * Fixed vertex layout matching Mesh OpenGL attribute locations:
 * 0: position, 1: normal, 2: uv, 3: tangent (reserved for normal mapping).
 */
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    glm::vec3 tangent;
};

struct SphereData {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
};

/**
 * Generates an indexed unit UV sphere with outward normals, seam-duplicated UVs,
 * and analytical tangents along longitude. Pure CPU math (no OpenGL dependency).
 */
class SphereGenerator {
public:
    static SphereData generate(int stacks = 48, int slices = 64);
};

} // namespace solar
