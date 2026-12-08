#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include "core/Texture.h"
#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * Saturn's translucent annulus rings rendered with alpha blending,
 * face culling disabled (visible from above and below), and depth writes off.
 */
class Rings {
public:
    Rings() = default;
    ~Rings() = default;

    /**
     * Generates a flat XZ annulus mesh from innerRadius to outerRadius (in Saturn-radius
     * multiples) with radial UV mapping (u = 0 inner edge, u = 1 outer edge) and loads
     * the translucent ring texture.
     */
    bool init(float innerRadius, float outerRadius, const std::string& texturePath, int segments = 128);

    /**
     * Renders the rings double-sided with sunlight scattering using the supplied model matrix
     * (caller enables alpha blending and disables depth writes).
     */
    void draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj,
              const glm::vec3& lightPos, const glm::vec3& lightColor) const;

    /** Returns true once shaders, annulus mesh, and ring texture are initialized. */
    bool isReady() const { return m_ready; }

private:
    Mesh m_mesh;
    Shader m_shader;
    Texture m_texture;
    bool m_ready = false;
};

} // namespace solar
