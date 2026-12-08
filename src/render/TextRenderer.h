#pragma once

#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * Bitmap font atlas text renderer for HUD and projected planet labels
 * (Week 3 ownership: Person D).
 */
class TextRenderer {
public:
    TextRenderer() = default;
    ~TextRenderer() = default;

    bool init(const std::string& atlasPath);
    void drawText(const std::string& text, float x, float y, float scale,
                  const glm::vec3& color, int screenWidth, int screenHeight) const;
};

} // namespace solar
