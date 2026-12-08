#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include "core/Texture.h"
#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * Saturn's translucent annulus rings rendered with alpha blending,
 * face culling off, and depth writes off (Week 3 ownership: Person C).
 */
class Rings {
public:
    Rings() = default;
    ~Rings() = default;

    bool init(float innerRadius, float outerRadius, const std::string& texturePath, int segments = 128);
    void draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj,
              const glm::vec3& lightPos, const glm::vec3& lightColor) const;
    bool isReady() const { return m_ready; }

private:
    Mesh m_mesh;
    Shader m_shader;
    Texture m_texture;
    bool m_ready = false;
};

} // namespace solar
