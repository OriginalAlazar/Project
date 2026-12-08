#include "util/SphereGenerator.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace solar {

SphereData SphereGenerator::generate(int stacks, int slices) {
    // Enforce a minimum tessellation so poles and triangles remain well-formed.
    stacks = std::max(stacks, 3);
    slices = std::max(slices, 3);

    SphereData data;
    // Duplicate the longitude seam vertex (j = 0 and j = slices) so UVs wrap cleanly
    // from 0.0 to 1.0 instead of interpolating backward across the entire texture.
    const int stride = slices + 1;
    data.vertices.reserve(static_cast<size_t>((stacks + 1) * stride));
    data.indices.reserve(static_cast<size_t>(stacks * slices * 6));

    const float pi = glm::pi<float>();
    const float twoPi = glm::two_pi<float>();

    for (int i = 0; i <= stacks; ++i) {
        const float vRatio = static_cast<float>(i) / static_cast<float>(stacks);
        const float phi = vRatio * pi; // 0 at North pole (+Y), pi at South pole (-Y)
        const float sinPhi = std::sin(phi);
        const float cosPhi = std::cos(phi);

        for (int j = 0; j <= slices; ++j) {
            const float u = static_cast<float>(j) / static_cast<float>(slices);
            const float theta = u * twoPi;
            const float sinTheta = std::sin(theta);
            const float cosTheta = std::cos(theta);

            // Right-handed sphere (+Y up, counter-clockwise eastward when viewed from +Y).
            const glm::vec3 pos(
                sinPhi * cosTheta,
                cosPhi,
                -sinPhi * sinTheta
            );
            // On a unit sphere centered at the origin, the outward normal equals position.
            const glm::vec3 normal = glm::normalize(pos);
            // v = 1 at North pole, 0 at South pole (matches stbi_set_flip_vertically_on_load(true)).
            const glm::vec2 uv(u, 1.0f - vRatio);
            // Analytical tangent along +u (increasing theta), orthogonal to normal and +v.
            const glm::vec3 tangent = glm::normalize(glm::vec3(-sinTheta, 0.0f, -cosTheta));

            data.vertices.push_back(Vertex{pos, normal, uv, tangent});
        }
    }

    // Connect adjacent latitude rings using counter-clockwise outward triangle winding.
    // Skip degenerate cap triangles at the North (i == 0) and South (i == stacks - 1) poles.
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
