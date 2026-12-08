#include "scene/AsteroidBelt.h"
#include "util/Config.h"
#include "util/SphereGenerator.h"

#include <cmath>
#include <cstddef>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <random>
#include <vector>

namespace solar {

AsteroidBelt::~AsteroidBelt() {
    destroy();
}

void AsteroidBelt::destroy() {
    if (m_instanceVbo != 0) {
        glDeleteBuffers(1, &m_instanceVbo);
        m_instanceVbo = 0;
    }
    m_count = 0;
}

bool AsteroidBelt::init(int count, float innerRadius, float outerRadius, unsigned int seed) {
    destroy();

    if (!m_shader.load(Config::assetPath("shaders/asteroid.vert"),
                       Config::assetPath("shaders/asteroid.frag"))) {
        std::cerr << "[AsteroidBelt] Failed to load asteroid shaders.\n";
        return false;
    }

    // Build a low-poly faceted rock from a sphere with deterministic radial displacement.
    SphereData rock = SphereGenerator::generate(6, 9);
    std::mt19937 rockRng(seed + 17u);
    std::uniform_real_distribution<float> jitter(0.75f, 1.25f);
    for (auto& v : rock.vertices) {
        const float factor = 0.85f + 0.15f * std::sin(v.position.x * 5.0f) * std::cos(v.position.y * 4.0f)
                           + 0.08f * (jitter(rockRng) - 1.0f);
        v.position *= factor;
    }
    // Recompute area-weighted vertex normals so faceted shading matches the displaced rock shape.
    for (auto& v : rock.vertices) {
        v.normal = glm::vec3(0.0f);
    }
    for (size_t i = 0; i + 2 < rock.indices.size(); i += 3) {
        const unsigned int i0 = rock.indices[i];
        const unsigned int i1 = rock.indices[i + 1];
        const unsigned int i2 = rock.indices[i + 2];
        const glm::vec3 e1 = rock.vertices[i1].position - rock.vertices[i0].position;
        const glm::vec3 e2 = rock.vertices[i2].position - rock.vertices[i0].position;
        const glm::vec3 fn = glm::cross(e1, e2);
        rock.vertices[i0].normal += fn;
        rock.vertices[i1].normal += fn;
        rock.vertices[i2].normal += fn;
    }
    for (auto& v : rock.vertices) {
        const float len = glm::length(v.normal);
        v.normal = (len > 1e-5f) ? (v.normal / len) : glm::vec3(0.0f, 1.0f, 0.0f);
    }
    m_mesh.upload(rock.vertices, rock.indices);

    // Populate deterministic per-instance model matrices so every run produces the same belt.
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> distAngle(0.0f, glm::two_pi<float>());
    std::uniform_real_distribution<float> distRadius(innerRadius, outerRadius);
    std::uniform_real_distribution<float> distHeight(-1.1f, 1.1f);
    std::uniform_real_distribution<float> distScale(0.06f, 0.19f);
    std::uniform_real_distribution<float> distAxis(-1.0f, 1.0f);

    std::vector<glm::mat4> matrices;
    matrices.reserve(static_cast<size_t>(count));

    for (int i = 0; i < count; ++i) {
        const float angle = distAngle(rng);
        const float radius = distRadius(rng);
        const float y = distHeight(rng);

        glm::mat4 model(1.0f);
        model = glm::translate(model, glm::vec3(radius * std::cos(angle), y, radius * std::sin(angle)));

        glm::vec3 axis(distAxis(rng), distAxis(rng), distAxis(rng));
        if (glm::length(axis) < 0.01f) {
            axis = glm::vec3(0.0f, 1.0f, 0.0f);
        }
        model = glm::rotate(model, distAngle(rng), glm::normalize(axis));
        // Non-uniform rock proportions showcase normal-matrix shading on irregular shapes.
        model = glm::scale(model, glm::vec3(distScale(rng), distScale(rng) * 0.78f, distScale(rng) * 1.15f));
        matrices.push_back(model);
    }

    glGenBuffers(1, &m_instanceVbo);
    glBindVertexArray(m_mesh.vao());
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(matrices.size() * sizeof(glm::mat4)),
                 matrices.data(),
                 GL_STATIC_DRAW);

    // A mat4 exceeds the 4-float limit per attribute slot, so bind it as 4 vec4 columns
    // on locations 4..7 with divisor=1 (advancing once per instance rather than per vertex).
    for (GLuint col = 0; col < 4; ++col) {
        const GLuint loc = 4 + col;
        glEnableVertexAttribArray(loc);
        glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, sizeof(glm::mat4),
                              reinterpret_cast<void*>(static_cast<size_t>(col) * sizeof(glm::vec4)));
        glVertexAttribDivisor(loc, 1);
    }

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    m_count = static_cast<GLsizei>(count);
    return true;
}

void AsteroidBelt::draw(const glm::mat4& view, const glm::mat4& proj, double elapsedDays,
                        float distanceScale, float sizeScale,
                        const glm::vec3& lightPos, const glm::vec3& lightColor,
                        const glm::vec3& viewPos) const {
    if (!isReady()) {
        return;
    }

    // Slow ~1700-day revolution period placed between Mars (687d) and Jupiter (4333d).
    const float beltAngle = static_cast<float>((elapsedDays / 1700.0) * glm::two_pi<double>());
    const glm::mat4 beltSpin = glm::rotate(glm::mat4(1.0f), beltAngle, glm::vec3(0.0f, 1.0f, 0.0f));

    m_shader.use();
    m_shader.setMat4("uView", view);
    m_shader.setMat4("uProj", proj);
    m_shader.setMat4("uBeltSpin", beltSpin);
    m_shader.setFloat("uDistanceScale", distanceScale);
    m_shader.setFloat("uSizeScale", sizeScale);
    m_shader.setVec3("uLightPos", lightPos);
    m_shader.setVec3("uLightColor", lightColor);
    m_shader.setVec3("uViewPos", viewPos);

    m_mesh.drawInstanced(m_count);
}

} // namespace solar
