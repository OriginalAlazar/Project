#include "render/Renderer.h"
#include "util/Config.h"
#include "util/SphereGenerator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

namespace solar {

namespace {

/**
 * Returns a distinct sRGB fallback tint per celestial body when its texture
 * file is absent from assets/textures/.
 */
std::array<unsigned char, 3> fallbackColorForBody(const std::string& name) {
    if (name == "Sun")      return {255, 210, 105};
    if (name == "Mercury")  return {165, 160, 155};
    if (name == "Venus")    return {225, 190, 130};
    if (name == "Earth")    return {65, 130, 215};
    if (name == "Mars")     return {200, 95, 65};
    if (name == "Jupiter")  return {210, 165, 120};
    if (name == "Saturn")   return {220, 195, 140};
    if (name == "Uranus")   return {135, 205, 220};
    if (name == "Neptune")  return {65, 105, 210};
    if (name == "Moon")     return {185, 185, 190};
    if (name == "Phobos")   return {140, 125, 115};
    if (name == "Io")       return {235, 205, 95};
    if (name == "Europa")   return {215, 220, 225};
    if (name == "Ganymede") return {165, 155, 145};
    if (name == "Titan")    return {225, 170, 95};
    if (name == "Titania")  return {175, 180, 185};
    if (name == "Triton")   return {205, 185, 190};
    return {160, 160, 160};
}

/**
 * Attempts to load a texture relative to the configured asset directory.
 * Returns false quietly if the file does not exist on disk so optional assets
 * trigger clean fallback colors instead of error noise.
 */
bool tryLoadTexture(const std::string& relativePath, bool srgb, Texture& outTex) {
    if (relativePath.empty()) {
        return false;
    }
    const std::string resolved = Config::assetPath(relativePath);
    if (!std::filesystem::exists(resolved)) {
        return false;
    }
    return outTex.load(resolved, srgb);
}

} // namespace

Renderer::~Renderer() {
    destroyOrbitMesh();
}

void Renderer::initOrbitMesh(int segments) {
    destroyOrbitMesh();

    std::vector<glm::vec3> vertices;
    vertices.reserve(static_cast<size_t>(segments));
    const float twoPi = glm::two_pi<float>();
    for (int i = 0; i < segments; ++i) {
        const float angle = (static_cast<float>(i) / static_cast<float>(segments)) * twoPi;
        vertices.emplace_back(std::cos(angle), 0.0f, std::sin(angle));
    }

    glGenVertexArrays(1, &m_orbitVao);
    glGenBuffers(1, &m_orbitVbo);

    glBindVertexArray(m_orbitVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_orbitVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(glm::vec3)),
                 vertices.data(),
                 GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);

    glBindVertexArray(0);
    m_orbitVertexCount = static_cast<GLsizei>(vertices.size());
}

void Renderer::destroyOrbitMesh() {
    if (m_orbitVbo != 0) {
        glDeleteBuffers(1, &m_orbitVbo);
        m_orbitVbo = 0;
    }
    if (m_orbitVao != 0) {
        glDeleteVertexArrays(1, &m_orbitVao);
        m_orbitVao = 0;
    }
    m_orbitVertexCount = 0;
}

bool Renderer::init(const SolarSystem& system) {
    if (!m_litShader.load(Config::assetPath("shaders/blinn_phong.vert"),
                          Config::assetPath("shaders/blinn_phong.frag")) ||
        !m_emissiveShader.load(Config::assetPath("shaders/emissive.vert"),
                               Config::assetPath("shaders/emissive.frag")) ||
        !m_orbitShader.load(Config::assetPath("shaders/orbit.vert"),
                            Config::assetPath("shaders/orbit.frag")) ||
        !m_cloudsShader.load(Config::assetPath("shaders/clouds.vert"),
                             Config::assetPath("shaders/clouds.frag"))) {
        std::cerr << "[Renderer] Failed to load core shaders.\n";
        return false;
    }

    // One shared unit sphere mesh is reused for the Sun, all 8 planets, all moons, and clouds.
    const SphereData sphereData = SphereGenerator::generate(48, 64);
    m_sphereMesh.upload(sphereData.vertices, sphereData.indices);
    initOrbitMesh(128);
    // Low-intensity linear specular fallback keeps non-ocean planets matte rather than glossy.
    m_defaultSpecular.createSolidRGBA(45, 45, 45, 255, false);

    const auto& bodies = system.bodies();
    m_bodyTextures.clear();
    m_bodyTextures.resize(bodies.size());
    m_earthIndex = -1;
    m_saturnIndex = -1;

    int loadedDiffuseCount = 0;
    for (size_t i = 0; i < bodies.size(); ++i) {
        const PlanetData& body = bodies[i];
        if (body.name == "Earth")  m_earthIndex = static_cast<int>(i);
        if (body.name == "Saturn") m_saturnIndex = static_cast<int>(i);

        BodyTextures& tex = m_bodyTextures[i];

        if (tryLoadTexture(body.diffusePath, true, tex.diffuse)) {
            ++loadedDiffuseCount;
        } else {
            const auto rgb = fallbackColorForBody(body.name);
            tex.diffuse.createSolidRGBA(rgb[0], rgb[1], rgb[2], 255, true);
        }

        // Color maps (diffuse, night) load as sRGB; data masks (specular, clouds, normal) load linear.
        tex.hasSpecular = tryLoadTexture(body.specularPath, false, tex.specular);
        tex.hasNight = tryLoadTexture(body.nightPath, true, tex.night);
        tex.hasClouds = tryLoadTexture(body.cloudsPath, false, tex.clouds);
        tex.hasNormal = tryLoadTexture(body.normalPath, false, tex.normal);
    }

    // Load equirectangular Milky Way cubemap, falling back to procedural stars if missing.
    const std::string starsPath = Config::assetPath("textures/stars_milky_way.jpg");
    if (!std::filesystem::exists(starsPath) || !m_skybox.loadEquirectangular(starsPath, 512)) {
        m_skybox.initProceduralStars(512);
    }

    // Saturn rings in Saturn-radius multiples (1.25 -> 2.35 clears Titan at 3.60/1.40 = 2.57).
    m_saturnRings.init(1.25f, 2.35f, "textures/saturn_rings.png", 128);

    // Deterministic instanced asteroid belt placed between Mars (27.5) and Jupiter (42.0).
    m_asteroidBelt.init(2200, 31.5f, 37.5f, Config::kAsteroidSeed);

    std::cout << "[Renderer] Loaded " << loadedDiffuseCount << "/" << bodies.size()
              << " diffuse planet textures.\n";
    return true;
}

void Renderer::render(const SolarSystem& system, const Camera& camera,
                      float aspectRatio, double elapsedDays) const {
    // 1. Clear color and depth buffers for the new frame.
    glClearColor(0.01f, 0.012f, 0.025f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const glm::mat4 view = camera.view();
    const glm::mat4 proj = camera.projection(aspectRatio);
    const glm::vec3 lightPos(0.0f, 0.0f, 0.0f);
    const glm::vec3 lightColor(1.0f, 0.96f, 0.9f);

    const auto& bodies = system.bodies();
    const auto& transforms = system.transforms();

    // 2. Draw opaque bodies (Sun with emissive shader; planets and moons with Blinn-Phong).
    for (size_t i = 0; i < bodies.size(); ++i) {
        const glm::mat4& model = transforms[i].modelMatrix;
        const BodyTextures& tex = m_bodyTextures[i];

        if (i == 0) {
            m_emissiveShader.use();
            m_emissiveShader.setMat4("uModel", model);
            m_emissiveShader.setMat4("uView", view);
            m_emissiveShader.setMat4("uProj", proj);
            m_emissiveShader.setVec3("uLightColor", lightColor);
            m_emissiveShader.setInt("uDiffuseMap", Config::kUnitDiffuse);
            tex.diffuse.bind(static_cast<GLuint>(Config::kUnitDiffuse));
        } else {
            m_litShader.use();
            m_litShader.setMat4("uModel", model);
            m_litShader.setMat4("uView", view);
            m_litShader.setMat4("uProj", proj);
            // Normal matrix preserves normal orthogonality under non-uniform scaling.
            m_litShader.setMat3("uNormalMatrix", glm::inverseTranspose(glm::mat3(model)));
            m_litShader.setVec3("uLightPos", lightPos);
            m_litShader.setVec3("uLightColor", lightColor);
            m_litShader.setVec3("uViewPos", camera.position());
            m_litShader.setInt("uDiffuseMap", Config::kUnitDiffuse);
            m_litShader.setInt("uSpecularMap", Config::kUnitSpecular);
            m_litShader.setInt("uNightMap", Config::kUnitNight);
            m_litShader.setInt("uHasNightMap", tex.hasNight ? 1 : 0);

            tex.diffuse.bind(static_cast<GLuint>(Config::kUnitDiffuse));
            const Texture& specTex = tex.hasSpecular ? tex.specular : m_defaultSpecular;
            specTex.bind(static_cast<GLuint>(Config::kUnitSpecular));
            if (tex.hasNight) {
                tex.night.bind(static_cast<GLuint>(Config::kUnitNight));
            }
        }

        m_sphereMesh.draw();
    }

    // 3. Draw instanced asteroid belt and alpha-blended XZ orbit lines.
    m_asteroidBelt.draw(view, proj, elapsedDays,
                        system.distanceScale(), system.sizeScale(),
                        lightPos, lightColor, camera.position());

    if (m_showOrbits && m_orbitVao != 0 && m_orbitVertexCount > 0) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE); // Orbit lines do not occlude objects behind them.

        m_orbitShader.use();
        m_orbitShader.setMat4("uView", view);
        m_orbitShader.setMat4("uProj", proj);

        const float distScale = system.distanceScale();
        glBindVertexArray(m_orbitVao);

        for (size_t i = 0; i < bodies.size(); ++i) {
            const PlanetData& body = bodies[i];
            if (body.orbitRadius <= 0.0f) {
                continue;
            }

            // Center planetary orbits at the origin and moon orbits at their parent's world position.
            glm::vec3 center(0.0f);
            if (body.parentIndex >= 0 && static_cast<size_t>(body.parentIndex) < i) {
                center = transforms[static_cast<size_t>(body.parentIndex)].worldPosition;
            }

            const float r = body.orbitRadius * distScale;
            glm::mat4 orbitModel(1.0f);
            orbitModel = glm::translate(orbitModel, center);
            orbitModel = glm::scale(orbitModel, glm::vec3(r, 1.0f, r));

            const bool isMoon = body.parentIndex > 0;
            m_orbitShader.setMat4("uModel", orbitModel);
            m_orbitShader.setVec3("uOrbitColor", isMoon ? glm::vec3(0.55f, 0.65f, 0.80f)
                                                        : glm::vec3(0.35f, 0.45f, 0.62f));
            m_orbitShader.setFloat("uOrbitAlpha", isMoon ? 0.28f : 0.42f);

            glDrawArrays(GL_LINE_LOOP, 0, m_orbitVertexCount);
        }

        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    // 4. Draw skybox after all opaque geometry (always filled even during wireframe inspection).
    if (m_wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    m_skybox.draw(view, proj);
    if (m_wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    // 5. Draw transparent objects (Saturn's rings & Earth's clouds) sorted back-to-front.
    struct TransparentItem {
        enum Kind { SaturnRings, EarthClouds } kind;
        float distSq;
    };
    std::vector<TransparentItem> transparentQueue;

    if (m_saturnIndex >= 0 && m_saturnRings.isReady()) {
        const glm::vec3 diff = transforms[static_cast<size_t>(m_saturnIndex)].worldPosition - camera.position();
        transparentQueue.push_back({TransparentItem::SaturnRings, glm::dot(diff, diff)});
    }
    if (m_earthIndex >= 0 && m_bodyTextures[static_cast<size_t>(m_earthIndex)].hasClouds) {
        const glm::vec3 diff = transforms[static_cast<size_t>(m_earthIndex)].worldPosition - camera.position();
        transparentQueue.push_back({TransparentItem::EarthClouds, glm::dot(diff, diff)});
    }

    if (!transparentQueue.empty()) {
        // Painter's order: draw the farther transparent object first so alpha blending composes accurately.
        std::sort(transparentQueue.begin(), transparentQueue.end(),
                  [](const TransparentItem& a, const TransparentItem& b) {
                      return a.distSq > b.distSq;
                  });

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE); // Keep depth test enabled against opaque planets, but disable depth writes.

        const float sizeScale = system.sizeScale();
        for (const auto& item : transparentQueue) {
            if (item.kind == TransparentItem::SaturnRings) {
                const size_t idx = static_cast<size_t>(m_saturnIndex);
                const PlanetData& saturn = bodies[idx];
                glm::mat4 ringModel(1.0f);
                ringModel = glm::translate(ringModel, transforms[idx].worldPosition);
                ringModel = glm::rotate(ringModel, saturn.axialTilt, glm::vec3(0.0f, 0.0f, 1.0f));
                ringModel = glm::scale(ringModel, glm::vec3(saturn.radius * sizeScale));
                m_saturnRings.draw(ringModel, view, proj, lightPos, lightColor);
            } else {
                const size_t idx = static_cast<size_t>(m_earthIndex);
                const PlanetData& earth = bodies[idx];
                // Cloud shell rotates slightly faster (1.15x) than Earth's surface for subtle atmospheric drift.
                const float cloudSpin = (earth.spinPeriod != 0.0f)
                    ? static_cast<float>((elapsedDays / static_cast<double>(earth.spinPeriod)) * glm::two_pi<double>() * 1.15)
                    : 0.0f;

                glm::mat4 cloudModel(1.0f);
                cloudModel = glm::translate(cloudModel, transforms[idx].worldPosition);
                cloudModel = glm::rotate(cloudModel, earth.axialTilt, glm::vec3(0.0f, 0.0f, 1.0f));
                cloudModel = glm::rotate(cloudModel, cloudSpin, glm::vec3(0.0f, 1.0f, 0.0f));
                cloudModel = glm::scale(cloudModel, glm::vec3(earth.radius * sizeScale * 1.018f));

                m_cloudsShader.use();
                m_cloudsShader.setMat4("uModel", cloudModel);
                m_cloudsShader.setMat4("uView", view);
                m_cloudsShader.setMat4("uProj", proj);
                m_cloudsShader.setMat3("uNormalMatrix", glm::inverseTranspose(glm::mat3(cloudModel)));
                m_cloudsShader.setVec3("uLightPos", lightPos);
                m_cloudsShader.setVec3("uLightColor", lightColor);
                m_cloudsShader.setInt("uCloudsMap", Config::kUnitClouds);
                m_bodyTextures[idx].clouds.bind(static_cast<GLuint>(Config::kUnitClouds));

                m_sphereMesh.draw();
            }
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
}

void Renderer::setWireframe(bool enabled) {
    m_wireframe = enabled;
    glPolygonMode(GL_FRONT_AND_BACK, m_wireframe ? GL_LINE : GL_FILL);
}

} // namespace solar
