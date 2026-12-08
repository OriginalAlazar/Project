#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace solar {

/**
 * Instanced asteroid belt positioned between Mars and Jupiter.
 * Uses a deterministic random seed and uploads per-instance model matrices
 * to a dedicated VBO with glVertexAttribDivisor so all rocks render in one draw call.
 */
class AsteroidBelt {
public:
    AsteroidBelt() = default;
    /** Releases the per-instance model matrix VBO. */
    ~AsteroidBelt();

    AsteroidBelt(const AsteroidBelt&) = delete;
    AsteroidBelt& operator=(const AsteroidBelt&) = delete;

    /**
     * Builds a displaced rocky mesh, generates `count` deterministic instance matrices
     * distributed between innerRadius and outerRadius, and binds attribute locations 4..7.
     */
    bool init(int count, float innerRadius, float outerRadius, unsigned int seed);

    /**
     * Renders all asteroid instances in a single glDrawElementsInstanced call,
     * applying belt revolution for `elapsedDays` and active scale-mode multipliers.
     */
    void draw(const glm::mat4& view, const glm::mat4& proj, double elapsedDays,
              float distanceScale, float sizeScale,
              const glm::vec3& lightPos, const glm::vec3& lightColor,
              const glm::vec3& viewPos) const;

    /** Returns true when instances and shaders have been initialized. */
    bool isReady() const { return m_count > 0 && m_instanceVbo != 0; }

private:
    /** Deletes the per-instance VBO and resets instance count. */
    void destroy();

    Mesh m_mesh;
    Shader m_shader;
    GLuint m_instanceVbo = 0;
    GLsizei m_count = 0;
};

} // namespace solar
