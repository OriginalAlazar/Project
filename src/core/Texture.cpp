#include "core/Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <iostream>

namespace solar {

Texture::~Texture() {
    destroy();
}

Texture::Texture(Texture&& other) noexcept : m_textureId(other.m_textureId) {
    other.m_textureId = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        destroy();
        m_textureId = other.m_textureId;
        other.m_textureId = 0;
    }
    return *this;
}

void Texture::destroy() {
    if (m_textureId != 0) {
        glDeleteTextures(1, &m_textureId);
        m_textureId = 0;
    }
}

bool Texture::load(const std::string& path, bool srgb) {
    // Flip vertically so image top row aligns with OpenGL UV v = 1.0 (North pole).
    stbi_set_flip_vertically_on_load(1);

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 0);
    if (!pixels) {
        std::cerr << "[Texture] Failed to load '" << path << "': "
                  << (stbi_failure_reason() ? stbi_failure_reason() : "unknown error") << "\n";
        return false;
    }

    // Choose sRGB internal formats for color textures so hardware linearizes samples on fetch.
    GLenum externalFormat = GL_RGB;
    GLenum internalFormat = srgb ? GL_SRGB8 : GL_RGB8;
    if (channels == 1) {
        externalFormat = GL_RED;
        internalFormat = GL_R8;
    } else if (channels == 4) {
        externalFormat = GL_RGBA;
        internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;
    }

    destroy();
    glGenTextures(1, &m_textureId);
    glBindTexture(GL_TEXTURE_2D, m_textureId);

    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat),
                 width, height, 0, externalFormat, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    // Equirectangular planet maps wrap horizontally (S) and clamp at the poles (T).
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Anisotropic filtering is an extension in OpenGL 3.3; guard to avoid GL_INVALID_ENUM.
    if (GLAD_GL_EXT_texture_filter_anisotropic) {
        GLfloat maxAniso = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(8.0f, maxAniso));
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);
    return true;
}

void Texture::createSolidRGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a, bool srgb) {
    destroy();
    const unsigned char pixel[4] = {r, g, b, a};
    const GLint internalFormat = srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8;

    glGenTextures(1, &m_textureId);
    glBindTexture(GL_TEXTURE_2D, m_textureId);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::setClampToEdge() {
    if (m_textureId == 0) {
        return;
    }
    glBindTexture(GL_TEXTURE_2D, m_textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::bind(GLuint unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_textureId);
}

} // namespace solar
