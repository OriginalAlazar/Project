#include "render/TextRenderer.h"
#include "util/Config.h"

#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>

namespace solar {

namespace {

// Unit [0, 1] 2D quad scaled and translated in ui_quad.vert via uRect (x, y, w, h).
constexpr float kUnitQuad[] = {
    0.0f, 0.0f,
    0.0f, 1.0f,
    1.0f, 1.0f,

    0.0f, 0.0f,
    1.0f, 1.0f,
    1.0f, 0.0f
};

// Monospace horizontal step ratio tuned for Consolas glyphs inside a 32x32 atlas cell.
constexpr float kAdvanceRatio = 0.52f;

} // namespace

TextRenderer::~TextRenderer() {
    destroy();
}

void TextRenderer::destroy() {
    if (m_rectVbo != 0) {
        glDeleteBuffers(1, &m_rectVbo);
        m_rectVbo = 0;
    }
    if (m_rectVao != 0) {
        glDeleteVertexArrays(1, &m_rectVao);
        m_rectVao = 0;
    }
    if (m_textVbo != 0) {
        glDeleteBuffers(1, &m_textVbo);
        m_textVbo = 0;
    }
    if (m_textVao != 0) {
        glDeleteVertexArrays(1, &m_textVao);
        m_textVao = 0;
    }
    m_ready = false;
}

bool TextRenderer::init(const std::string& atlasPath) {
    destroy();

    if (!m_rectShader.load(Config::assetPath("shaders/ui_quad.vert"),
                           Config::assetPath("shaders/ui_quad.frag")) ||
        !m_textShader.load(Config::assetPath("shaders/text.vert"),
                           Config::assetPath("shaders/text.frag"))) {
        std::cerr << "[TextRenderer] Failed to load UI/text shaders.\n";
        return false;
    }

    if (!m_atlas.load(atlasPath, false)) {
        std::cerr << "[TextRenderer] Failed to load font atlas: " << atlasPath << "\n";
        return false;
    }
    m_atlas.setClampToEdge();

    glGenVertexArrays(1, &m_rectVao);
    glGenBuffers(1, &m_rectVbo);
    glBindVertexArray(m_rectVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_rectVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kUnitQuad), kUnitQuad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr);
    glBindVertexArray(0);

    // Pre-allocate a dynamic VBO large enough for 256 characters (6 verts * 4 floats each).
    glGenVertexArrays(1, &m_textVao);
    glGenBuffers(1, &m_textVbo);
    glBindVertexArray(m_textVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_textVbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sizeof(float) * 24 * 256), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                          reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);

    m_ready = true;
    return true;
}

void TextRenderer::drawRect(float x, float y, float width, float height,
                            const glm::vec4& color, int screenWidth, int screenHeight) const {
    if (!m_ready || screenWidth <= 0 || screenHeight <= 0) {
        return;
    }

    // Orthographic projection with top-left origin (0, 0) matching screen pixel coordinates.
    const glm::mat4 proj = glm::ortho(
        0.0f, static_cast<float>(screenWidth),
        static_cast<float>(screenHeight), 0.0f);

    m_rectShader.use();
    m_rectShader.setMat4("uProj", proj);
    m_rectShader.setVec4("uRect", glm::vec4(x, y, width, height));
    m_rectShader.setVec4("uColor", color);

    glBindVertexArray(m_rectVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void TextRenderer::drawText(const std::string& text, float x, float y, float pixelHeight,
                            const glm::vec3& color, int screenWidth, int screenHeight,
                            float alpha) const {
    if (!m_ready || text.empty() || screenWidth <= 0 || screenHeight <= 0) {
        return;
    }

    const float cellSize = pixelHeight;
    const float advance = pixelHeight * kAdvanceRatio;
    const float cellStep = 1.0f / 16.0f;

    std::vector<float> verts;
    verts.reserve(text.size() * 24);

    float cursorX = x;
    for (unsigned char ch : text) {
        if (ch >= 32 && ch < 127) {
            const int col = ch % 16;
            const int row = ch / 16;
            const float u0 = static_cast<float>(col) * cellStep;
            const float u1 = u0 + cellStep;
            // Texture::load flips vertically on load, so image row 0 sits at OpenGL v = 1.0.
            const float vTop = 1.0f - static_cast<float>(row) * cellStep;
            const float vBot = 1.0f - static_cast<float>(row + 1) * cellStep;

            const float x0 = cursorX;
            const float y0 = y;
            const float x1 = cursorX + cellSize;
            const float y1 = y + cellSize;

            const float quad[24] = {
                x0, y0, u0, vTop,
                x0, y1, u0, vBot,
                x1, y1, u1, vBot,

                x0, y0, u0, vTop,
                x1, y1, u1, vBot,
                x1, y0, u1, vTop
            };
            verts.insert(verts.end(), quad, quad + 24);
        }
        cursorX += advance;
    }

    if (verts.empty()) {
        return;
    }

    const glm::mat4 proj = glm::ortho(
        0.0f, static_cast<float>(screenWidth),
        static_cast<float>(screenHeight), 0.0f);

    m_textShader.use();
    m_textShader.setMat4("uProj", proj);
    m_textShader.setInt("uFontAtlas", 0);
    m_textShader.setVec4("uTextColor", glm::vec4(color, alpha));
    m_atlas.bind(0);

    glBindVertexArray(m_textVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_textVbo);

    const size_t maxFloats = 24 * 256;
    const size_t countFloats = std::min(verts.size(), maxFloats);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    static_cast<GLsizeiptr>(countFloats * sizeof(float)),
                    verts.data());
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(countFloats / 4));

    glBindVertexArray(0);
}

float TextRenderer::measureTextWidth(const std::string& text, float pixelHeight) const {
    if (text.empty()) {
        return 0.0f;
    }
    return static_cast<float>(text.size()) * (pixelHeight * kAdvanceRatio);
}

} // namespace solar
