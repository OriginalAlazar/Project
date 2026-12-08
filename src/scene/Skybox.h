#pragma once

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace solar {

/**
 * Starfield cubemap skybox rendered after opaque geometry with GL_LEQUAL depth
 * and depth writes disabled (Week 2 ownership: Person D).
 */
class Skybox {
public:
    Skybox() = default;
    ~Skybox() = default;

    bool loadCubemap(const std::vector<std::string>& facePaths);
    void draw(const glm::mat4& view, const glm::mat4& proj) const;
};

} // namespace solar
