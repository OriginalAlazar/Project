#pragma once

#include <glm/glm.hpp>

namespace solar {

/**
 * Instanced asteroid belt between Mars and Jupiter using a deterministic seed
 * and per-instance model matrices via glVertexAttribDivisor (Week 3: Person A).
 */
class AsteroidBelt {
public:
    AsteroidBelt() = default;
    ~AsteroidBelt() = default;

    void init(int count, float innerRadius, float outerRadius, unsigned int seed);
    void draw(const glm::mat4& view, const glm::mat4& proj) const;
};

} // namespace solar
