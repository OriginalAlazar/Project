#pragma once

#include "core/Mesh.h"
#include "core/Shader.h"
#include "core/Texture.h"
#include "scene/AsteroidBelt.h"
#include "scene/Camera.h"
#include "scene/Rings.h"
#include "scene/Skybox.h"
#include "scene/SolarSystem.h"
#include <glad/glad.h>
#include <vector>

namespace solar {

struct BodyTextures {
    Texture diffuse;
    Texture specular;
    Texture night;
    Texture clouds;
    Texture normal;
    bool hasSpecular = false;
    bool hasNight = false;
    bool hasClouds = false;
    bool hasNormal = false;
};

/**
 * Coordinates the frame order from Section 5:
 * 1. Clear color/depth
 * 2. Opaque bodies (emissive Sun + lit planets/Moon)
 * 3. Asteroid belt (instanced) and orbit lines
 * 4. Skybox (GL_LEQUAL, depth write off)
 * 5. Transparent objects back-to-front (rings, clouds)
 * 6. HUD and labels
 * (Week 2 ownership: Person A).
 */
class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool init(const SolarSystem& system);
    void render(const SolarSystem& system, const Camera& camera,
                float aspectRatio, double elapsedDays) const;

    void setWireframe(bool enabled);
    bool isWireframe() const { return m_wireframe; }

    void setShowOrbits(bool enabled) { m_showOrbits = enabled; }
    bool showOrbits() const { return m_showOrbits; }

private:
    void initOrbitMesh(int segments = 128);
    void destroyOrbitMesh();

    Shader m_litShader;
    Shader m_emissiveShader;
    Shader m_orbitShader;
    Shader m_cloudsShader;
    Mesh m_sphereMesh;
    Texture m_defaultSpecular;
    std::vector<BodyTextures> m_bodyTextures;

    Skybox m_skybox;
    Rings m_saturnRings;
    AsteroidBelt m_asteroidBelt;

    int m_earthIndex = -1;
    int m_saturnIndex = -1;

    GLuint m_orbitVao = 0;
    GLuint m_orbitVbo = 0;
    GLsizei m_orbitVertexCount = 0;

    bool m_wireframe = false;
    bool m_showOrbits = true;
};

} // namespace solar
