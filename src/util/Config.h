#pragma once

#include <filesystem>
#include <string>

namespace solar {

/**
 * Selects between a compact, easy-to-inspect scene scale and a wider
 * less-compressed layout (toggled at runtime via M or the HUD).
 */
enum class ScaleMode {
    Friendly,       ///< Default visually balanced sizes and orbit radii.
    LessCompressed  ///< Wider orbit distances (2.5x) and smaller bodies (0.7x).
};

/**
 * Central configuration constants and asset path resolution.
 * Keeps camera frustum, zoom limits, texture unit contracts, and scale-mode
 * multipliers in one place so every module stays consistent.
 */
struct Config {
    static constexpr int kDefaultWindowWidth = 1280;
    static constexpr int kDefaultWindowHeight = 720;
    static constexpr const char* kWindowTitle = "Solar System - OpenGL 3.3";

    // Camera frustum (looks down -Z in right-handed view space, +Y up).
    // Near plane is kept >= 0.2 to preserve 24-bit depth buffer precision at large distances.
    static constexpr float kFovRadians = 0.78539816339f; // 45 degrees
    static constexpr float kMinFovDegrees = 18.0f;
    static constexpr float kMaxFovDegrees = 75.0f;
    static constexpr float kNearPlane = 0.2f;
    static constexpr float kFarPlaneFriendly = 2000.0f;
    static constexpr float kFarPlaneLessCompressed = 10000.0f;

    // Zoom and distance bounds so the camera cannot clip inside bodies or drift away.
    static constexpr float kDefaultOverviewDistance = 62.0f;
    static constexpr float kMinOrbitZoom = 2.0f;
    static constexpr float kMaxOrbitZoomFriendly = 220.0f;
    static constexpr float kMaxOrbitZoomLessCompressed = 520.0f;
    static constexpr float kMaxFlyDistanceFriendly = 240.0f;
    static constexpr float kMaxFlyDistanceLessCompressed = 560.0f;

    // Fixed texture unit assignments (shared contract across all GLSL shaders).
    static constexpr int kUnitDiffuse = 0;
    static constexpr int kUnitSpecular = 1;
    static constexpr int kUnitNight = 2;
    static constexpr int kUnitClouds = 3;
    static constexpr int kUnitNormal = 4;

    // Deterministic seed for repeatable asteroid belt generation across runs.
    static constexpr unsigned int kAsteroidSeed = 20261208u;

    /**
     * Returns the perspective far-plane distance appropriate for the active scale mode.
     */
    static float farPlane(ScaleMode mode) {
        return mode == ScaleMode::Friendly ? kFarPlaneFriendly : kFarPlaneLessCompressed;
    }

    /**
     * Resolves an asset-relative path (e.g. "shaders/blinn_phong.vert") against
     * SOLAR_ASSET_DIR or local "assets" directories so clean clones run from any CWD.
     */
    static std::string assetPath(const std::string& relativePath) {
        namespace fs = std::filesystem;
        const fs::path rel(relativePath);

#ifdef SOLAR_ASSET_DIR
        const fs::path configured = fs::path(SOLAR_ASSET_DIR) / rel;
        if (fs::exists(configured)) {
            return configured.string();
        }
#endif
        const fs::path localAssets = fs::path("assets") / rel;
        if (fs::exists(localAssets)) {
            return localAssets.string();
        }
        const fs::path parentAssets = fs::path("..") / "assets" / rel;
        if (fs::exists(parentAssets)) {
            return parentAssets.string();
        }
#ifdef SOLAR_ASSET_DIR
        return configured.string();
#else
        return localAssets.string();
#endif
    }
};

} // namespace solar
