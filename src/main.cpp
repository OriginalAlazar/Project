#include "core/Mesh.h"
#include "core/Shader.h"
#include "core/Texture.h"
#include "core/Window.h"
#include "render/Renderer.h"
#include "scene/Camera.h"
#include "scene/SolarSystem.h"
#include "util/Config.h"
#include "util/SimClock.h"
#include "util/SphereGenerator.h"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <iostream>

int main() {
    using namespace solar;

    Window window;
    if (!window.init(Config::kDefaultWindowWidth, Config::kDefaultWindowHeight, Config::kWindowTitle)) {
        return 1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_MULTISAMPLE);

    Shader litShader;
    Shader emissiveShader;
    if (!litShader.load(Config::assetPath("shaders/blinn_phong.vert"),
                        Config::assetPath("shaders/blinn_phong.frag")) ||
        !emissiveShader.load(Config::assetPath("shaders/emissive.vert"),
                             Config::assetPath("shaders/emissive.frag"))) {
        std::cerr << "[Main] Failed to load starter shaders.\n";
        return 1;
    }

    const SphereData sphereData = SphereGenerator::generate(48, 64);
    Mesh sphereMesh;
    sphereMesh.upload(sphereData.vertices, sphereData.indices);

    // Starter fallback textures so a clean clone renders immediately before 2K maps are added
    Texture sunTex;
    sunTex.createSolidRGBA(255, 210, 110, 255, true);

    Texture planetFallbackTex;
    planetFallbackTex.createSolidRGBA(90, 145, 220, 255, true);

    Texture moonFallbackTex;
    moonFallbackTex.createSolidRGBA(180, 180, 185, 255, true);

    Texture defaultSpecTex;
    defaultSpecTex.createSolidRGBA(120, 120, 120, 255, false);

    // Try loading Earth/Sun/Moon textures if already present in assets/textures/
    Texture earthTex;
    const bool hasEarthTex = earthTex.load(Config::assetPath("textures/earth_day.jpg"), true);

    Camera camera(glm::vec3(0.0f, 14.0f, 36.0f));
    SolarSystem solarSystem;
    SimClock clock(15.0);
    Renderer renderer;

    double lastTime = glfwGetTime();
    bool prevSpace = false;
    bool prevR = false;
    bool prevF1 = false;
    bool prevLBracket = false;
    bool prevRBracket = false;

    while (!window.shouldClose()) {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastTime);
        lastTime = now;

        window.pollEvents();
        GLFWwindow* rawWindow = window.handle();

        // Simple one-shot key edge checks for starter controls
        const bool spaceNow = glfwGetKey(rawWindow, GLFW_KEY_SPACE) == GLFW_PRESS;
        if (spaceNow && !prevSpace) clock.togglePause();
        prevSpace = spaceNow;

        const bool rNow = glfwGetKey(rawWindow, GLFW_KEY_R) == GLFW_PRESS;
        if (rNow && !prevR) clock.reverse();
        prevR = rNow;

        const bool f1Now = glfwGetKey(rawWindow, GLFW_KEY_F1) == GLFW_PRESS;
        if (f1Now && !prevF1) renderer.setWireframe(!renderer.isWireframe());
        prevF1 = f1Now;

        const bool lbNow = glfwGetKey(rawWindow, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS;
        if (lbNow && !prevLBracket) clock.slowDown();
        prevLBracket = lbNow;

        const bool rbNow = glfwGetKey(rawWindow, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS;
        if (rbNow && !prevRBracket) clock.speedUp();
        prevRBracket = rbNow;

        const InputState input = window.consumeInput();
        camera.update(dt, input);
        clock.update(dt);
        solarSystem.update(clock.elapsedDays());

        glClearColor(0.01f, 0.012f, 0.025f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const glm::mat4 view = camera.view();
        const glm::mat4 proj = camera.projection(window.aspectRatio());
        const glm::vec3 lightPos(0.0f, 0.0f, 0.0f);
        const glm::vec3 lightColor(1.0f, 0.96f, 0.9f);

        const auto& bodies = solarSystem.bodies();
        const auto& transforms = solarSystem.transforms();

        for (size_t i = 0; i < bodies.size(); ++i) {
            const glm::mat4& model = transforms[i].modelMatrix;

            if (i == 0) {
                emissiveShader.use();
                emissiveShader.setMat4("uModel", model);
                emissiveShader.setMat4("uView", view);
                emissiveShader.setMat4("uProj", proj);
                emissiveShader.setVec3("uLightColor", lightColor);
                emissiveShader.setInt("uDiffuseMap", Config::kUnitDiffuse);
                sunTex.bind(static_cast<GLuint>(Config::kUnitDiffuse));
            } else {
                litShader.use();
                litShader.setMat4("uModel", model);
                litShader.setMat4("uView", view);
                litShader.setMat4("uProj", proj);
                litShader.setMat3("uNormalMatrix", glm::inverseTranspose(glm::mat3(model)));
                litShader.setVec3("uLightPos", lightPos);
                litShader.setVec3("uLightColor", lightColor);
                litShader.setVec3("uViewPos", camera.position());
                litShader.setInt("uDiffuseMap", Config::kUnitDiffuse);
                litShader.setInt("uSpecularMap", Config::kUnitSpecular);

                if (bodies[i].name == "Earth" && hasEarthTex) {
                    earthTex.bind(static_cast<GLuint>(Config::kUnitDiffuse));
                } else if (bodies[i].name == "Moon") {
                    moonFallbackTex.bind(static_cast<GLuint>(Config::kUnitDiffuse));
                } else {
                    planetFallbackTex.bind(static_cast<GLuint>(Config::kUnitDiffuse));
                }
                defaultSpecTex.bind(static_cast<GLuint>(Config::kUnitSpecular));
            }

            sphereMesh.draw();
        }

        window.swapBuffers();
    }

    return 0;
}
