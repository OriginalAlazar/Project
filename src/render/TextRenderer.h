#pragma once

#include "core/Shader.h"
#include "core/Texture.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * Bitmap font atlas text and 2D UI quad renderer for the corner control panel,
 * controls help, and projected 3D planet labels (pure OpenGL, no external GUI library).
 */
class TextRenderer {
public:
    TextRenderer() = default;
    /** Releases owned VAO/VBO buffers for UI quads and text batches. */
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    /**
     * Loads the UI/text shaders, loads the 16x16 ASCII font atlas texture,
     * and allocates static quad + dynamic character VBOs.
     */
    bool init(const std::string& atlasPath);

    /**
     * Draws a solid or alpha-blended 2D rectangle in screen pixel coordinates
     * (top-left origin (0, 0)).
     */
    void drawRect(float x, float y, float width, float height,
                  const glm::vec4& color, int screenWidth, int screenHeight) const;

    /**
     * Renders an ASCII string as textured character quads indexed into the 16x16 atlas.
     */
    void drawText(const std::string& text, float x, float y, float pixelHeight,
                  const glm::vec3& color, int screenWidth, int screenHeight,
                  float alpha = 1.0f) const;

    /**
     * Returns the horizontal pixel width of `text` rendered at `pixelHeight`
     * for centering labels and button text.
     */
    float measureTextWidth(const std::string& text, float pixelHeight) const;

    /** Returns true if shaders, atlas texture, and vertex arrays initialized cleanly. */
    bool isReady() const { return m_ready; }

private:
    /** Frees owned OpenGL buffers and vertex arrays. */
    void destroy();

    Shader m_rectShader;
    Shader m_textShader;
    Texture m_atlas;

    GLuint m_rectVao = 0;
    GLuint m_rectVbo = 0;
    GLuint m_textVao = 0;
    GLuint m_textVbo = 0;
    bool m_ready = false;
};

} // namespace solar
