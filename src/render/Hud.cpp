#include "render/Hud.h"
#include <cstdio>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

namespace solar {

namespace {

/** Returns true if 2D point `p` lies inside the axis-aligned rectangle (x, y, w, h). */
bool pointInRect(const glm::vec2& p, float x, float y, float w, float h) {
    return p.x >= x && p.x <= (x + w) && p.y >= y && p.y <= (y + h);
}

} // namespace

bool Hud::init() {
    return m_text.init(Config::assetPath("fonts/font_atlas.png"));
}

bool Hud::isPointOverPanel(const glm::vec2& cursor) const {
    const float h = m_collapsed ? kHeaderHeight : kPanelHeight;
    return pointInRect(cursor, kMargin, kMargin, kPanelWidth, h);
}

std::vector<HudButton> Hud::buildButtons(const HudState& state) const {
    std::vector<HudButton> buttons;
    const float x0 = kMargin + 10.0f;
    const float y0 = kMargin;
    const float innerW = kPanelWidth - 20.0f;

    // Header collapse toggle button ('-' when expanded, '+' when collapsed).
    buttons.push_back({kMargin + kPanelWidth - 34.0f, y0 + 5.0f, 24.0f, 22.0f,
                       m_collapsed ? "+" : "-", HudAction::ToggleCollapse, false});
    if (m_collapsed) {
        return buttons;
    }

    // Focus cycling buttons (< and >) aligned on the Focus readout line.
    buttons.push_back({x0 + innerW - 56.0f, y0 + 40.0f, 26.0f, 22.0f, "<", HudAction::PrevBody, false});
    buttons.push_back({x0 + innerW - 26.0f, y0 + 40.0f, 26.0f, 22.0f, ">", HudAction::NextBody, false});

    // Time control row (4 equal-width buttons).
    const float timeY = y0 + 114.0f;
    const float gap = 6.0f;
    const float btnW4 = (innerW - gap * 3.0f) * 0.25f;
    buttons.push_back({x0 + 0.0f * (btnW4 + gap), timeY, btnW4, 26.0f,
                       state.paused ? "Play" : "Pause", HudAction::TogglePause, state.paused});
    buttons.push_back({x0 + 1.0f * (btnW4 + gap), timeY, btnW4, 26.0f,
                       "Slow-", HudAction::SlowDown, false});
    buttons.push_back({x0 + 2.0f * (btnW4 + gap), timeY, btnW4, 26.0f,
                       "Fast+", HudAction::SpeedUp, false});
    buttons.push_back({x0 + 3.0f * (btnW4 + gap), timeY, btnW4, 26.0f,
                       "Rev", HudAction::Reverse, state.reversed});

    // View & mode toggles (3 rows x 2 columns).
    const float btnW2 = (innerW - gap) * 0.5f;
    const float row1Y = y0 + 150.0f;
    const float row2Y = y0 + 182.0f;
    const float row3Y = y0 + 214.0f;

    buttons.push_back({x0, row1Y, btnW2, 26.0f,
                       state.showOrbits ? "Orbits: ON" : "Orbits: OFF",
                       HudAction::ToggleOrbits, state.showOrbits});
    buttons.push_back({x0 + btnW2 + gap, row1Y, btnW2, 26.0f,
                       state.showLabels ? "Labels: ON" : "Labels: OFF",
                       HudAction::ToggleLabels, state.showLabels});

    buttons.push_back({x0, row2Y, btnW2, 26.0f,
                       state.scaleMode == ScaleMode::Friendly ? "Scale: Friendly" : "Scale: Wide",
                       HudAction::ToggleScale, state.scaleMode == ScaleMode::LessCompressed});
    buttons.push_back({x0 + btnW2 + gap, row2Y, btnW2, 26.0f,
                       state.cameraMode == CameraMode::Orbit ? "Cam: Orbit" : "Cam: Fly",
                       HudAction::ToggleCameraMode, state.cameraMode == CameraMode::Fly});

    buttons.push_back({x0, row3Y, btnW2, 26.0f,
                       state.wireframe ? "Wireframe: ON" : "Wireframe",
                       HudAction::ToggleWireframe, state.wireframe});
    buttons.push_back({x0 + btnW2 + gap, row3Y, btnW2, 26.0f,
                       "Reset View", HudAction::ResetView, false});

    return buttons;
}

HudAction Hud::handleMouse(const glm::vec2& cursor, bool leftClicked) {
    if (!leftClicked) {
        return HudAction::None;
    }
    const auto buttons = buildButtons(HudState{});
    for (const auto& btn : buttons) {
        if (pointInRect(cursor, btn.x, btn.y, btn.w, btn.h)) {
            return btn.action;
        }
    }
    return HudAction::None;
}

void Hud::drawLabels(const SolarSystem& system, const Camera& camera, const HudState& state,
                     int screenWidth, int screenHeight) const {
    if (!state.showLabels) {
        return;
    }

    const glm::mat4 view = camera.view();
    const glm::mat4 proj = camera.projection(
        screenHeight > 0 ? static_cast<float>(screenWidth) / static_cast<float>(screenHeight) : 1.0f);
    const glm::vec4 viewport(0.0f, 0.0f, static_cast<float>(screenWidth), static_cast<float>(screenHeight));

    const auto& bodies = system.bodies();
    const auto& transforms = system.transforms();
    const float sizeScale = system.sizeScale();
    const glm::vec3 camPos = camera.position();

    for (size_t i = 0; i < bodies.size(); ++i) {
        const PlanetData& body = bodies[i];
        const glm::vec3 worldPos = transforms[i].worldPosition;
        const float distToCam = glm::length(worldPos - camPos);

        // Hide minor moon labels when zoomed far out unless the moon or its parent is focused.
        const bool isMoon = body.parentIndex > 0;
        if (isMoon && distToCam > 22.0f &&
            state.focusedIndex != i &&
            static_cast<int>(state.focusedIndex) != body.parentIndex) {
            continue;
        }

        // Project a point slightly above the body's North pole into OpenGL window coordinates.
        const glm::vec3 anchor = worldPos + glm::vec3(0.0f, body.radius * sizeScale * 1.35f + 0.15f, 0.0f);
        const glm::vec3 projected = glm::project(anchor, view, proj, viewport);
        // Reject labels behind the camera (z < 0) or beyond the far clip plane (z > 1).
        if (projected.z < 0.0f || projected.z > 1.0f) {
            continue;
        }

        const float textH = isMoon ? 14.0f : 16.0f;
        const float textW = m_text.measureTextWidth(body.name, textH);
        const float sx = projected.x - textW * 0.5f;
        // Convert glm::project's bottom-left Y origin to TextRenderer's top-left Y origin.
        const float sy = static_cast<float>(screenHeight) - projected.y - textH;

        if (sx + textW < 0.0f || sx > static_cast<float>(screenWidth) ||
            sy + textH < 0.0f || sy > static_cast<float>(screenHeight)) {
            continue;
        }

        const bool isFocused = (state.focusedIndex == i);
        const glm::vec3 labelColor = isFocused
            ? glm::vec3(1.0f, 0.85f, 0.35f)
            : (isMoon ? glm::vec3(0.72f, 0.80f, 0.92f) : glm::vec3(0.90f, 0.94f, 1.0f));

        m_text.drawRect(sx - 4.0f, sy - 1.0f, textW + 8.0f, textH + 2.0f,
                        glm::vec4(0.03f, 0.05f, 0.09f, 0.55f), screenWidth, screenHeight);
        m_text.drawText(body.name, sx, sy, textH, labelColor, screenWidth, screenHeight, 0.95f);
    }
}

void Hud::draw(const SolarSystem& system, const Camera& camera, const HudState& state,
               const glm::vec2& cursor, int screenWidth, int screenHeight) const {
    if (!m_text.isReady() || screenWidth <= 0 || screenHeight <= 0) {
        return;
    }

    // Snapshot 3D pipeline state so the 2D HUD pass leaves OpenGL state clean.
    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);

    GLint prevPolyMode[2] = {GL_FILL, GL_FILL};
    glGetIntegerv(GL_POLYGON_MODE, prevPolyMode);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Always draw UI quads solid even in wireframe mode.

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Draw 3D planet labels first so the corner panel renders cleanly on top.
    drawLabels(system, camera, state, screenWidth, screenHeight);

    const float panelH = m_collapsed ? kHeaderHeight : kPanelHeight;
    // Draw panel border, semi-transparent backdrop, and header bar.
    m_text.drawRect(kMargin - 1.0f, kMargin - 1.0f, kPanelWidth + 2.0f, panelH + 2.0f,
                    glm::vec4(0.28f, 0.42f, 0.65f, 0.45f), screenWidth, screenHeight);
    m_text.drawRect(kMargin, kMargin, kPanelWidth, panelH,
                    glm::vec4(0.05f, 0.07f, 0.12f, 0.84f), screenWidth, screenHeight);
    m_text.drawRect(kMargin, kMargin, kPanelWidth, kHeaderHeight,
                    glm::vec4(0.09f, 0.14f, 0.23f, 0.92f), screenWidth, screenHeight);

    char headerBuf[64];
    std::snprintf(headerBuf, sizeof(headerBuf), "SOLAR PANEL   %d FPS", state.fps);
    m_text.drawText(headerBuf, kMargin + 10.0f, kMargin + 7.0f, 17.0f,
                    glm::vec3(0.92f, 0.96f, 1.0f), screenWidth, screenHeight);

    const auto buttons = buildButtons(state);

    if (!m_collapsed) {
        const float x0 = kMargin + 10.0f;
        const float y0 = kMargin;

        char focusBuf[64];
        std::snprintf(focusBuf, sizeof(focusBuf), "Focus: %s", state.focusedName.c_str());
        m_text.drawText(focusBuf, x0, y0 + 42.0f, 17.0f,
                        glm::vec3(1.0f, 0.86f, 0.40f), screenWidth, screenHeight);

        char speedBuf[64];
        const char* statusTag = state.paused ? "PAUSED" : (state.reversed ? "REV" : "FWD");
        std::snprintf(speedBuf, sizeof(speedBuf), "Speed: %.2g d/s [%s]",
                      state.daysPerSecond, statusTag);
        m_text.drawText(speedBuf, x0, y0 + 68.0f, 16.0f,
                        glm::vec3(0.84f, 0.90f, 0.98f), screenWidth, screenHeight);

        char dayBuf[64];
        std::snprintf(dayBuf, sizeof(dayBuf), "Day: %.1f", state.elapsedDays);
        m_text.drawText(dayBuf, x0, y0 + 89.0f, 16.0f,
                        glm::vec3(0.72f, 0.80f, 0.92f), screenWidth, screenHeight);

        m_text.drawText("Drag/Arrows:Orbit  Wheel:Zoom", x0, y0 + 252.0f, 14.0f,
                        glm::vec3(0.62f, 0.70f, 0.82f), screenWidth, screenHeight);
        m_text.drawText("0-9:Focus  H:Hide  Esc:Quit", x0, y0 + 272.0f, 14.0f,
                        glm::vec3(0.62f, 0.70f, 0.82f), screenWidth, screenHeight);
    }

    // Render interactive buttons with hover and active-state highlighting.
    for (const auto& btn : buttons) {
        const bool hovered = pointInRect(cursor, btn.x, btn.y, btn.w, btn.h);
        glm::vec4 bg(0.14f, 0.20f, 0.30f, 0.90f);
        if (btn.active) {
            bg = hovered ? glm::vec4(0.26f, 0.48f, 0.74f, 0.98f)
                         : glm::vec4(0.20f, 0.39f, 0.62f, 0.94f);
        } else if (hovered) {
            bg = glm::vec4(0.22f, 0.30f, 0.44f, 0.96f);
        }

        m_text.drawRect(btn.x, btn.y, btn.w, btn.h, bg, screenWidth, screenHeight);

        const float textH = 15.0f;
        const float textW = m_text.measureTextWidth(btn.label, textH);
        const float tx = btn.x + (btn.w - textW) * 0.5f;
        const float ty = btn.y + (btn.h - textH) * 0.5f;
        m_text.drawText(btn.label, tx, ty, textH,
                        glm::vec3(0.95f, 0.97f, 1.0f), screenWidth, screenHeight);
    }

    glPolygonMode(GL_FRONT_AND_BACK, static_cast<GLenum>(prevPolyMode[0]));
    if (!blendWasEnabled) glDisable(GL_BLEND);
    if (cullWasEnabled)   glEnable(GL_CULL_FACE);
    if (depthWasEnabled)  glEnable(GL_DEPTH_TEST);
}

} // namespace solar
