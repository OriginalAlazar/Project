#include "util/SphereGenerator.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace solar {

SphereData SphereGenerator::generate(int stacks, int slices) {
    stacks = std::max(stacks, 3);
    slices = std::max(slices, 3);

    SphereData data;
    const int stride = slices + 1; // +1 duplicates the seam vertex so UVs wrap cleanly at u = 1.0
    data.vertices.reserve(static_cast<size_t>((stacks + 1) * stride));
    data.indices.reserve(static_cast<size_t>(stacks * slices * 6));

    const float pi = glm::pi<float>();
    const float twoPi = glm::two_pi<float>();

    for (int i = 0; i <= stacks; ++i) {
        const float vRatio = static_cast<float>(i) / static_cast<float>(stacks);
        const float phi = vRatio * pi;
        const float sinPhi = std::sin(phi);
        const float cosPhi = std::cos(phi);

        for (int j = 0; j <= slices; ++j) {
            const float u = static_cast<float>(j) / static_cast<float>(slices);
            const float theta = u * twoPi;
            const float sinTheta = std::sin(theta);
            const float cosTheta = std::cos(theta);

            // Right-handed sphere (+Y up, CCW eastward from North pole)
            const glm::vec3 pos(
                sinPhi * cosTheta,
                cosPhi,
                -sinPhi * sinTheta
            );
            const glm::vec3 normal = glm::normalize(pos);
            // v = 1 at North pole, 0 at South pole (matches stbi_set_flip_vertically_on_load(true))
            const glm::vec2 uv(u, 1.0f - vRatio);
            const glm::vec3 tangent = glm::normalize(glm::vec3(-sinTheta, 0.0f, -cosTheta));

            data.vertices.push_back(Vertex{pos, normal, uv, tangent});
        }
    }

    // Counter-clockwise outward triangle winding
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            const unsigned int k1 = static_cast<unsigned int>(i * stride + j);
            const unsigned int k2 = static_cast<unsigned int>((i + 1) * stride + j);

            if (i != 0) {
                data.indices.push_back(k1);
                data.indices.push_back(k2);
                data.indices.push_back(k1 + 1);
            }
            if (i != stacks - 1) {
                data.indices.push_back(k1 + 1);
                data.indices.push_back(k2);
                data.indices.push_back(k2 + 1);
            }
        }
    }

    return data;
}

} // namespace solar
