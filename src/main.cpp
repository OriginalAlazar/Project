#include "core/Window.h"
#include "render/Hud.h"
#include "render/Renderer.h"
#include "scene/Camera.h"
#include "scene/SolarSystem.h"
#include "util/Config.h"
#include "util/SimClock.h"

#include <GLFW/glfw3.h>
#include <iostream>
#include <string>

/**
 * Application entry point for the OpenGL 3.3 Core Solar System viewer.
 * Supports `--smoke-test` to run an automated 5-frame GPU render check and
 * assert zero OpenGL errors; otherwise launches the interactive render loop.
 */
int main(int argc, char** argv) {
    using namespace solar;

    bool smokeTest = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--smoke-test") {
            smokeTest = true;
        }
    }

    Window window;
    if (!window.init(Config::kDefaultWindowWidth, Config::kDefaultWindowHeight, Config::kWindowTitle)) {
        return 1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    Camera camera;
    SolarSystem solarSystem;
    SimClock clock(8.0);
    Renderer renderer;
    if (!renderer.init(solarSystem)) {
        std::cerr << "[Main] Renderer initialization failed.\n";
        return 1;
    }

    Hud hud;
    if (!hud.init()) {
        std::cerr << "[Main] HUD font initialization failed.\n";
        if (smokeTest) {
            return 1;
        }
    }

    size_t focusedIndex = 0; // Start orbiting the Sun (0) so the system stays centered
    bool showLabels = true;

    // Focuses the Orbit camera on body `index` (or resets overview for the Sun at index 0).
    auto focusBody = [&](size_t index) {
        const auto& bodies = solarSystem.bodies();
        const auto& transforms = solarSystem.transforms();
        if (index >= bodies.size()) {
            return;
        }
        focusedIndex = index;
        if (focusedIndex == 0) {
            camera.resetOverview();
        } else {
            camera.focusOn(transforms[focusedIndex].worldPosition,
                           bodies[focusedIndex].radius * solarSystem.sizeScale());
        }
    };

    // Switches between Friendly and LessCompressed scales and re-frames the focused body.
    auto toggleScale = [&]() {
        solarSystem.toggleScaleMode();
        camera.setScaleMode(solarSystem.scaleMode());
        solarSystem.update(clock.elapsedDays());
        if (camera.mode() == CameraMode::Orbit) {
            focusBody(focusedIndex);
        }
    };

    if (smokeTest) {
        // Exercise multiple focus targets, scale modes, camera modes, and wireframe
        // while asserting zero OpenGL errors across every rendered pass.
        for (int frame = 0; frame < 5; ++frame) {
            window.pollEvents();
            clock.update(0.1);
            solarSystem.update(clock.elapsedDays());

            if (frame == 1) focusBody(3); // Earth + Moon + clouds
            if (frame == 2) { focusBody(6); toggleScale(); } // Saturn + rings + Wide scale
            if (frame == 3) { camera.toggleMode(); renderer.setWireframe(true); }
            if (frame == 4) { toggleScale(); renderer.setWireframe(false); focusBody(0); }

            const auto& bodies = solarSystem.bodies();
            const auto& transforms = solarSystem.transforms();
            if (camera.mode() == CameraMode::Orbit && focusedIndex < transforms.size()) {
                camera.setOrbitTarget(transforms[focusedIndex].worldPosition);
            }
            camera.update(0.016f, InputState{});

            renderer.render(solarSystem, camera, window.aspectRatio(), clock.elapsedDays());

            HudState hudState;
            hudState.focusedIndex = focusedIndex;
            hudState.focusedName = focusedIndex < bodies.size() ? bodies[focusedIndex].name : "";
            hudState.elapsedDays = clock.elapsedDays();
            hudState.daysPerSecond = clock.daysPerSecond();
            hudState.cameraMode = camera.mode();
            hudState.scaleMode = solarSystem.scaleMode();
            hudState.showOrbits = renderer.showOrbits();
            hudState.showLabels = showLabels;
            hudState.wireframe = renderer.isWireframe();
            hudState.fps = 60;

            hud.draw(solarSystem, camera, hudState, glm::vec2(0.0f), window.width(), window.height());
            window.swapBuffers();

            GLenum glErr = GL_NO_ERROR;
            while ((glErr = glGetError()) != GL_NO_ERROR) {
                std::cerr << "[SmokeTest] OpenGL error 0x" << std::hex << glErr << std::dec
                          << " on frame " << frame << "\n";
                return 1;
            }
        }
        std::cout << "[SmokeTest] PASSED: 5 frames rendered with 0 OpenGL errors.\n";
        return 0;
    }

    double lastTime = glfwGetTime();
    double fpsTimer = 0.0;
    int fpsFrames = 0;
    int currentFps = 60;

    // Edge-triggered key helper so held keys fire toggles once per press.
    auto keyTriggered = [](GLFWwindow* win, int key, bool& prev) {
        const bool down = glfwGetKey(win, key) == GLFW_PRESS;
        const bool triggered = down && !prev;
        prev = down;
        return triggered;
    };

    bool prevSpace = false;
    bool prevR = false;
    bool prevF1 = false;
    bool prevC = false;
    bool prevM = false;
    bool prevO = false;
    bool prevL = false;
    bool prevH = false;
    bool prevHome = false;
    bool prevLBracket = false;
    bool prevRBracket = false;
    bool prevDigit[10] = {};

    while (!window.shouldClose()) {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastTime);
        lastTime = now;

        fpsTimer += static_cast<double>(dt);
        ++fpsFrames;
        if (fpsTimer >= 0.5) {
            currentFps = static_cast<int>(static_cast<double>(fpsFrames) / fpsTimer + 0.5);
            fpsTimer = 0.0;
            fpsFrames = 0;
        }

        window.pollEvents();
        GLFWwindow* rawWindow = window.handle();

        if (keyTriggered(rawWindow, GLFW_KEY_SPACE, prevSpace)) clock.togglePause();
        if (keyTriggered(rawWindow, GLFW_KEY_R, prevR)) clock.reverse();
        if (keyTriggered(rawWindow, GLFW_KEY_F1, prevF1)) renderer.setWireframe(!renderer.isWireframe());
        if (keyTriggered(rawWindow, GLFW_KEY_O, prevO)) renderer.setShowOrbits(!renderer.showOrbits());
        if (keyTriggered(rawWindow, GLFW_KEY_L, prevL)) showLabels = !showLabels;
        if (keyTriggered(rawWindow, GLFW_KEY_H, prevH)) hud.toggleCollapsed();
        if (keyTriggered(rawWindow, GLFW_KEY_LEFT_BRACKET, prevLBracket)) clock.slowDown();
        if (keyTriggered(rawWindow, GLFW_KEY_RIGHT_BRACKET, prevRBracket)) clock.speedUp();
        if (keyTriggered(rawWindow, GLFW_KEY_C, prevC)) camera.toggleMode();
        if (keyTriggered(rawWindow, GLFW_KEY_M, prevM)) toggleScale();
        if (keyTriggered(rawWindow, GLFW_KEY_HOME, prevHome)) focusBody(0);

        const glm::vec2 cursor = window.cursorPosition();
        const bool overPanel = !window.isCursorCaptured() && hud.isPointOverPanel(cursor);
        window.setDragBlocked(overPanel);
        const bool leftClicked = window.consumeLeftClick();

        switch (hud.handleMouse(cursor, leftClicked)) {
        case HudAction::ToggleCollapse:   hud.toggleCollapsed(); break;
        case HudAction::TogglePause:      clock.togglePause(); break;
        case HudAction::SlowDown:         clock.slowDown(); break;
        case HudAction::SpeedUp:          clock.speedUp(); break;
        case HudAction::Reverse:          clock.reverse(); break;
        case HudAction::PrevBody: {
            const size_t n = solarSystem.bodies().size();
            focusBody((focusedIndex + n - 1) % n);
            break;
        }
        case HudAction::NextBody: {
            const size_t n = solarSystem.bodies().size();
            focusBody((focusedIndex + 1) % n);
            break;
        }
        case HudAction::ToggleOrbits:     renderer.setShowOrbits(!renderer.showOrbits()); break;
        case HudAction::ToggleScale:      toggleScale(); break;
        case HudAction::ToggleLabels:     showLabels = !showLabels; break;
        case HudAction::ToggleCameraMode: camera.toggleMode(); break;
        case HudAction::ToggleWireframe:  renderer.setWireframe(!renderer.isWireframe()); break;
        case HudAction::ResetView:        focusBody(0); break;
        case HudAction::None:             break;
        }

        clock.update(dt);
        solarSystem.update(clock.elapsedDays());

        const auto& bodies = solarSystem.bodies();
        const auto& transforms = solarSystem.transforms();

        for (int d = 0; d <= 9; ++d) {
            if (keyTriggered(rawWindow, GLFW_KEY_0 + d, prevDigit[d]) &&
                static_cast<size_t>(d) < bodies.size()) {
                focusBody(static_cast<size_t>(d));
            }
        }

        if (camera.mode() == CameraMode::Orbit && focusedIndex < transforms.size()) {
            camera.setOrbitTarget(transforms[focusedIndex].worldPosition);
        }

        const InputState input = window.consumeInput();
        camera.update(dt, input);

        renderer.render(solarSystem, camera, window.aspectRatio(), clock.elapsedDays());

        HudState hudState;
        hudState.focusedIndex = focusedIndex;
        hudState.focusedName = focusedIndex < bodies.size() ? bodies[focusedIndex].name : "";
        hudState.elapsedDays = clock.elapsedDays();
        hudState.daysPerSecond = clock.daysPerSecond();
        hudState.paused = clock.isPaused();
        hudState.reversed = clock.isReversed();
        hudState.cameraMode = camera.mode();
        hudState.scaleMode = solarSystem.scaleMode();
        hudState.showOrbits = renderer.showOrbits();
        hudState.showLabels = showLabels;
        hudState.wireframe = renderer.isWireframe();
        hudState.fps = currentFps;

        hud.draw(solarSystem, camera, hudState, cursor, window.width(), window.height());
        window.swapBuffers();
    }

    return 0;
}
