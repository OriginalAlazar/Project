#pragma once

#include "scene/Camera.h"
#include "scene/SolarSystem.h"

namespace solar {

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
    ~Renderer() = default;

    void setWireframe(bool enabled);
    bool isWireframe() const { return m_wireframe; }

private:
    bool m_wireframe = false;
};

} // namespace solar
