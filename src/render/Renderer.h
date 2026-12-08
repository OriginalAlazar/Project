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

/**
 * Per-body texture set owned by Renderer.
 * Optional maps (specular, night, clouds, normal) track availability flags
 * so shaders and render passes know whether to bind them.
 */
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
 * Coordinates the 6-stage frame order from Section 5:
 * 1. Clear color/depth
 * 2. Opaque bodies (emissive Sun + Blinn-Phong planets/moons)
 * 3. Instanced asteroid belt and alpha-blended orbit lines
 * 4. Starfield Skybox (GL_LEQUAL, depth writes off)
 * 5. Transparent objects sorted back-to-front (Saturn's rings, Earth's clouds)
 * 6. HUD and projected labels (drawn separately by Hud::draw)
 */
class Renderer {
public:
    Renderer() = default;
    /** Releases the orbit-line VAO/VBO and owned render sub-systems. */
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    /**
     * Loads shaders, generates the shared unit sphere and orbit circle meshes,
     * loads per-body textures (with per-body fallback colors), and initializes
     * the Milky Way skybox, Saturn's rings, and the 2,200-asteroid belt.
     */
    bool init(const SolarSystem& system);

    /**
     * Executes stages 1 through 5 of the rendering pipeline for the current frame.
     */
    void render(const SolarSystem& system, const Camera& camera,
                float aspectRatio, double elapsedDays) const;

    /** Enables or disables GL_LINE polygon mode for inspecting sphere/ring meshes. */
    void setWireframe(bool enabled);
    /** Returns true if wireframe polygon mode is active. */
    bool isWireframe() const { return m_wireframe; }

    /** Shows or hides orbital path rings around planets and moons. */
    void setShowOrbits(bool enabled) { m_showOrbits = enabled; }
    /** Returns true if orbital path lines are currently drawn. */
    bool showOrbits() const { return m_showOrbits; }

private:
    /** Uploads a 128-segment unit XZ circle as a GL_LINE_LOOP vertex array. */
    void initOrbitMesh(int segments = 128);
    /** Frees the orbit VAO and VBO if allocated. */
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
