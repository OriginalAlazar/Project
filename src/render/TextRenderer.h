#pragma once

#include "core/Shader.h"
#include "core/Texture.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * Bitmap font atlas text and 2D UI quad renderer for the corner control panel,
 * controls help, and projected 3D planet labels (no external GUI library).
 */
class TextRenderer {
public:
    TextRenderer() = default;
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    bool init(const std::string& atlasPath);

    void drawRect(float x, float y, float width, float height,
                  const glm::vec4& color, int screenWidth, int screenHeight) const;

    void drawText(const std::string& text, float x, float y, float pixelHeight,
                  const glm::vec3& color, int screenWidth, int screenHeight,
                  float alpha = 1.0f) const;

    float measureTextWidth(const std::string& text, float pixelHeight) const;
    bool isReady() const { return m_ready; }

private:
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
