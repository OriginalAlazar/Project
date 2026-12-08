#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>

namespace solar {

/**
 * Instanced asteroid belt between Mars and Jupiter using a deterministic seed
 * and per-instance model matrices via glVertexAttribDivisor (Week 3: Person A).
 */
class AsteroidBelt {
public:
    AsteroidBelt() = default;
    ~AsteroidBelt();

    AsteroidBelt(const AsteroidBelt&) = delete;
    AsteroidBelt& operator=(const AsteroidBelt&) = delete;

    bool init(int count, float innerRadius, float outerRadius, unsigned int seed);
    void draw(const glm::mat4& view, const glm::mat4& proj, double elapsedDays,
              float distanceScale, float sizeScale,
              const glm::vec3& lightPos, const glm::vec3& lightColor,
              const glm::vec3& viewPos) const;
    bool isReady() const { return m_count > 0 && m_instanceVbo != 0; }

private:
    void destroy();

    Mesh m_mesh;
    Shader m_shader;
    GLuint m_instanceVbo = 0;
    GLsizei m_count = 0;
};

} // namespace solar
