#pragma once

#include "render/TextRenderer.h"
#include "scene/Camera.h"
#include "scene/SolarSystem.h"
#include "util/Config.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace solar {

enum class HudAction {
    None,
    ToggleCollapse,
    TogglePause,
    SlowDown,
    SpeedUp,
    Reverse,
    PrevBody,
    NextBody,
    ToggleOrbits,
    ToggleScale,
    ToggleLabels,
    ToggleCameraMode,
    ToggleWireframe,
    ResetView
};

struct HudState {
    size_t focusedIndex = 0;
    std::string focusedName;
    double elapsedDays = 0.0;
    double daysPerSecond = 8.0;
    bool paused = false;
    bool reversed = false;
    CameraMode cameraMode = CameraMode::Orbit;
    ScaleMode scaleMode = ScaleMode::Friendly;
    bool showOrbits = true;
    bool showLabels = true;
    bool wireframe = false;
    int fps = 0;
};

struct HudButton {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    std::string label;
    HudAction action = HudAction::None;
    bool active = false;
};

/**
 * Corner control panel (time speed, focus selector, view toggles, controls help)
 * and 3D projected planet labels rendered with TextRenderer.
 */
class Hud {
public:
    bool init();

    bool isPointOverPanel(const glm::vec2& cursor) const;
    HudAction handleMouse(const glm::vec2& cursor, bool leftClicked);

    void draw(const SolarSystem& system, const Camera& camera, const HudState& state,
              const glm::vec2& cursor, int screenWidth, int screenHeight) const;

    void toggleCollapsed() { m_collapsed = !m_collapsed; }
    bool isCollapsed() const { return m_collapsed; }

private:
    std::vector<HudButton> buildButtons(const HudState& state) const;
    void drawLabels(const SolarSystem& system, const Camera& camera, const HudState& state,
                    int screenWidth, int screenHeight) const;

    TextRenderer m_text;
    bool m_collapsed = false;

    static constexpr float kMargin = 14.0f;
    static constexpr float kPanelWidth = 276.0f;
    static constexpr float kHeaderHeight = 32.0f;
    static constexpr float kPanelHeight = 312.0f;
};

} // namespace solar
