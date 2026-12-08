#pragma once

#include <glad/glad.h>
#include <string>

namespace solar {

/**
 * RAII 2D texture wrapper supporting sRGB (diffuse/night) and linear (specular/normal/clouds)
 * color spaces, mipmaps, and guarded anisotropic filtering.
 */
class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    bool load(const std::string& path, bool srgb);
    void createSolidRGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a, bool srgb = false);
    void setClampToEdge();
    void bind(GLuint unit) const;

    GLuint id() const { return m_textureId; }

private:
    void destroy();

    GLuint m_textureId = 0;
};

} // namespace solar
