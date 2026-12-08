#include "scene/Rings.h"
#include "util/Config.h"
#include "util/SphereGenerator.h"

#include <cmath>
#include <filesystem>
#include <glad/glad.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <iostream>
#include <vector>

namespace solar {

bool Rings::init(float innerRadius, float outerRadius, const std::string& texturePath, int segments) {
    if (!m_shader.load(Config::assetPath("shaders/rings.vert"),
                       Config::assetPath("shaders/rings.frag"))) {
        std::cerr << "[Rings] Failed to load ring shaders.\n";
        return false;
    }

    const std::string resolved = Config::assetPath(texturePath);
    if (!texturePath.empty() && std::filesystem::exists(resolved)) {
        if (!m_texture.load(resolved, true)) {
            m_texture.createSolidRGBA(215, 195, 155, 180, true);
        }
    } else {
        m_texture.createSolidRGBA(215, 195, 155, 180, true);
    }
    // Clamp radial UVs so inner and outer edges do not bleed across u = 0 / 1.
    m_texture.setClampToEdge();

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(static_cast<size_t>((segments + 1) * 2));
    indices.reserve(static_cast<size_t>(segments * 6));

    const float twoPi = glm::two_pi<float>();
    const glm::vec3 up(0.0f, 1.0f, 0.0f);

    // Build an annulus strip in the XZ plane with u=0 at innerRadius and u=1 at outerRadius.
    for (int i = 0; i <= segments; ++i) {
        const float angle = (static_cast<float>(i) / static_cast<float>(segments)) * twoPi;
        const float c = std::cos(angle);
        const float s = std::sin(angle);
        const glm::vec3 tangent(-s, 0.0f, c);

        vertices.push_back(Vertex{
            glm::vec3(innerRadius * c, 0.0f, innerRadius * s),
            up,
            glm::vec2(0.0f, 0.5f),
            tangent
        });
        vertices.push_back(Vertex{
            glm::vec3(outerRadius * c, 0.0f, outerRadius * s),
            up,
            glm::vec2(1.0f, 0.5f),
            tangent
        });
    }

    for (int i = 0; i < segments; ++i) {
        const unsigned int base = static_cast<unsigned int>(i * 2);
        indices.push_back(base);
        indices.push_back(base + 1);
        indices.push_back(base + 2);

        indices.push_back(base + 2);
        indices.push_back(base + 1);
        indices.push_back(base + 3);
    }

    m_mesh.upload(vertices, indices);
    m_ready = true;
    return true;
}

void Rings::draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& proj,
                 const glm::vec3& lightPos, const glm::vec3& lightColor) const {
    if (!m_ready) {
        return;
    }

    // Disable backface culling so the flat ring plane is visible from both above and below.
    glDisable(GL_CULL_FACE);

    m_shader.use();
    m_shader.setMat4("uModel", model);
    m_shader.setMat4("uView", view);
    m_shader.setMat4("uProj", proj);
    m_shader.setMat3("uNormalMatrix", glm::inverseTranspose(glm::mat3(model)));
    m_shader.setVec3("uLightPos", lightPos);
    m_shader.setVec3("uLightColor", lightColor);
    m_shader.setInt("uDiffuseMap", Config::kUnitDiffuse);

    m_texture.bind(static_cast<GLuint>(Config::kUnitDiffuse));
    m_mesh.draw();

    glEnable(GL_CULL_FACE);
}

} // namespace solar
