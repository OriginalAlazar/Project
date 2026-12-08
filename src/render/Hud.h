#pragma once

#include "render/TextRenderer.h"
#include "scene/Camera.h"
#include "scene/SolarSystem.h"
#include "util/Config.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace solar {

/**
 * User action emitted when a button in the corner control panel is clicked.
 */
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

/**
 * Snapshot of simulation and render state displayed inside the corner HUD.
 */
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

/**
 * Screen-space clickable button rectangle and display metadata.
 */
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
 * Interactive corner control panel (time speed, body focus cycling, view toggles,
 * controls help) and 3D projected planet labels rendered with TextRenderer.
 */
class Hud {
public:
    /** Initializes the underlying TextRenderer with the bitmap font atlas. */
    bool init();

    /**
     * Returns true if the cursor lies inside the visible corner panel bounds,
     * allowing Window to block accidental camera drags over UI controls.
     */
    bool isPointOverPanel(const glm::vec2& cursor) const;

    /**
     * Hit-tests clickable buttons when leftClicked is true and returns the triggered HudAction.
     */
    HudAction handleMouse(const glm::vec2& cursor, bool leftClicked);

    /**
     * Renders 3D projected planet labels followed by the 2D corner control panel,
     * preserving existing depth, cull, blend, and polygon-mode GL state.
     */
    void draw(const SolarSystem& system, const Camera& camera, const HudState& state,
              const glm::vec2& cursor, int screenWidth, int screenHeight) const;

    /** Collapses or expands the corner control panel body (leaving the header bar visible). */
    void toggleCollapsed() { m_collapsed = !m_collapsed; }
    /** Returns true if the corner panel is currently collapsed to its header bar. */
    bool isCollapsed() const { return m_collapsed; }

private:
    /** Builds the shared button layout used for both rendering and mouse hit-testing. */
    std::vector<HudButton> buildButtons(const HudState& state) const;

    /** Projects visible 3D celestial body coordinates to 2D screen labels via glm::project. */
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
