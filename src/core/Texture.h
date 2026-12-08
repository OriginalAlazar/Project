#pragma once

#include <glad/glad.h>
#include <string>

namespace solar {

/**
 * Move-only RAII 2D texture wrapper supporting sRGB (diffuse/night) and linear
 * (specular/normal/clouds/UI) color spaces, mipmaps, and guarded anisotropic filtering.
 */
class Texture {
public:
    Texture() = default;
    /** Releases the OpenGL texture handle if allocated. */
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    /**
     * Loads an image via stb_image, generates mipmaps, and configures filtering.
     * Set srgb=true for color textures (diffuse/night) so shaders sample linear light.
     */
    bool load(const std::string& path, bool srgb);

    /**
     * Creates a 1x1 solid RGBA fallback texture (used when an optional asset is absent).
     */
    void createSolidRGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a, bool srgb = false);

    /**
     * Switches wrap mode on S and T axes to GL_CLAMP_TO_EDGE (used for rings and font atlas).
     */
    void setClampToEdge();

    /** Activates texture unit `unit` and binds this texture to GL_TEXTURE_2D. */
    void bind(GLuint unit) const;

    /** Returns the raw OpenGL texture handle (0 if uninitialized). */
    GLuint id() const { return m_textureId; }

private:
    /** Deletes the OpenGL texture handle if non-zero. */
    void destroy();

    GLuint m_textureId = 0;
};

} // namespace solar
