#pragma once

#include <glm/glm.hpp>

namespace solar {

/**
 * Saturn's translucent annulus rings rendered with alpha blending,
 * face culling off, and depth writes off (Week 3 ownership: Person C).
 */
class Rings {
public:
    Rings() = default;
    ~Rings() = default;

    void init(float innerRadius, float outerRadius, int segments = 96);
    void draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj) const;
};

} // namespace solar
