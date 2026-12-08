#include "scene/Skybox.h"
#include "util/Config.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <iostream>
#include <random>
#include <stb_image.h>

namespace solar {

namespace {

// Unit cube centered at the origin; viewed from inside so translation-stripped views surround the camera.
constexpr float kSkyboxVertices[] = {
    -1.0f,  1.0f, -1.0f,  -1.0f, -1.0f, -1.0f,   1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,   1.0f,  1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,

    -1.0f, -1.0f,  1.0f,  -1.0f, -1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,
    -1.0f,  1.0f, -1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f, -1.0f,  1.0f,

     1.0f, -1.0f, -1.0f,   1.0f, -1.0f,  1.0f,   1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,   1.0f,  1.0f, -1.0f,   1.0f, -1.0f, -1.0f,

    -1.0f, -1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,   1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,   1.0f, -1.0f,  1.0f,  -1.0f, -1.0f,  1.0f,

    -1.0f,  1.0f, -1.0f,   1.0f,  1.0f, -1.0f,   1.0f,  1.0f,  1.0f,
     1.0f,  1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f,  1.0f, -1.0f,

    -1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f,
     1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,   1.0f, -1.0f,  1.0f
};

/**
 * Maps normalized face coordinates (u, v in [-1, 1]) to a 3D unit direction vector
 * matching the OpenGL cubemap face coordinate convention (+X, -X, +Y, -Y, +Z, -Z).
 */
glm::vec3 cubemapDirection(int face, float u, float v) {
    switch (face) {
    case 0: return glm::normalize(glm::vec3( 1.0f,   -v,   -u));
    case 1: return glm::normalize(glm::vec3(-1.0f,   -v,    u));
    case 2: return glm::normalize(glm::vec3(   u,  1.0f,    v));
    case 3: return glm::normalize(glm::vec3(   u, -1.0f,   -v));
    case 4: return glm::normalize(glm::vec3(   u,   -v,  1.0f));
    default: return glm::normalize(glm::vec3(  -u,   -v, -1.0f));
    }
}

} // namespace

Skybox::~Skybox() {
    destroy();
}

void Skybox::destroy() {
    if (m_cubemapTex != 0) {
        glDeleteTextures(1, &m_cubemapTex);
        m_cubemapTex = 0;
    }
    if (m_vbo != 0) {
        glDeleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_vao != 0) {
        glDeleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
}

bool Skybox::initGeometryAndShader() {
    if (!m_shader.load(Config::assetPath("shaders/skybox.vert"),
                       Config::assetPath("shaders/skybox.frag"))) {
        std::cerr << "[Skybox] Failed to load skybox shaders.\n";
        return false;
    }

    if (m_vao == 0) {
        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glBindVertexArray(m_vao);
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(kSkyboxVertices), kSkyboxVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glBindVertexArray(0);
    }
    return true;
}

bool Skybox::loadCubemap(const std::vector<std::string>& facePaths) {
    if (facePaths.size() != 6 || !initGeometryAndShader()) {
        return false;
    }

    // Cubemap faces follow top-left image origin convention; do not flip vertically.
    stbi_set_flip_vertically_on_load(0);
    if (m_cubemapTex != 0) {
        glDeleteTextures(1, &m_cubemapTex);
    }
    glGenTextures(1, &m_cubemapTex);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_cubemapTex);

    for (unsigned int i = 0; i < 6; ++i) {
        int width = 0;
        int height = 0;
        int channels = 0;
        unsigned char* data = stbi_load(facePaths[i].c_str(), &width, &height, &channels, 3);
        if (!data) {
            std::cerr << "[Skybox] Failed to load cubemap face '" << facePaths[i] << "'\n";
            glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
            glDeleteTextures(1, &m_cubemapTex);
            m_cubemapTex = 0;
            return false;
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_SRGB8,
                     width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    return true;
}

bool Skybox::loadEquirectangular(const std::string& path, int faceSize) {
    if (!initGeometryAndShader()) {
        return false;
    }

    stbi_set_flip_vertically_on_load(0);
    int eqW = 0;
    int eqH = 0;
    int channels = 0;
    unsigned char* eqPixels = stbi_load(path.c_str(), &eqW, &eqH, &channels, 3);
    if (!eqPixels) {
        return false;
    }

    if (m_cubemapTex != 0) {
        glDeleteTextures(1, &m_cubemapTex);
    }
    glGenTextures(1, &m_cubemapTex);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_cubemapTex);

    std::vector<unsigned char> faceBuf(static_cast<size_t>(faceSize * faceSize * 3));
    const float pi = glm::pi<float>();
    const float twoPi = glm::two_pi<float>();

    // Resample spherical (theta, phi) equirectangular coordinates onto each of the 6 cube faces.
    for (int face = 0; face < 6; ++face) {
        for (int y = 0; y < faceSize; ++y) {
            const float v = 2.0f * (static_cast<float>(y) + 0.5f) / static_cast<float>(faceSize) - 1.0f;
            for (int x = 0; x < faceSize; ++x) {
                const float u = 2.0f * (static_cast<float>(x) + 0.5f) / static_cast<float>(faceSize) - 1.0f;
                const glm::vec3 dir = cubemapDirection(face, u, v);

                float theta = std::atan2(dir.z, dir.x);
                if (theta < 0.0f) theta += twoPi;
                const float phi = std::acos(std::clamp(dir.y, -1.0f, 1.0f));

                const float eqU = theta / twoPi;
                const float eqV = phi / pi;

                const int px = std::clamp(static_cast<int>(eqU * static_cast<float>(eqW - 1)), 0, eqW - 1);
                const int py = std::clamp(static_cast<int>(eqV * static_cast<float>(eqH - 1)), 0, eqH - 1);

                const size_t srcIdx = static_cast<size_t>((py * eqW + px) * 3);
                const size_t dstIdx = static_cast<size_t>((y * faceSize + x) * 3);
                faceBuf[dstIdx + 0] = eqPixels[srcIdx + 0];
                faceBuf[dstIdx + 1] = eqPixels[srcIdx + 1];
                faceBuf[dstIdx + 2] = eqPixels[srcIdx + 2];
            }
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_SRGB8,
                     faceSize, faceSize, 0, GL_RGB, GL_UNSIGNED_BYTE, faceBuf.data());
    }

    stbi_image_free(eqPixels);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    return true;
}

void Skybox::initProceduralStars(int faceSize) {
    if (!initGeometryAndShader()) {
        return;
    }

    if (m_cubemapTex != 0) {
        glDeleteTextures(1, &m_cubemapTex);
    }
    glGenTextures(1, &m_cubemapTex);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_cubemapTex);

    std::mt19937 rng(424242u);
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    std::vector<unsigned char> faceBuf(static_cast<size_t>(faceSize * faceSize * 3));

    for (int face = 0; face < 6; ++face) {
        std::fill(faceBuf.begin(), faceBuf.end(), static_cast<unsigned char>(3));
        const int starCount = (faceSize * faceSize) / 220;
        for (int s = 0; s < starCount; ++s) {
            const int x = static_cast<int>(dist01(rng) * static_cast<float>(faceSize - 1));
            const int y = static_cast<int>(dist01(rng) * static_cast<float>(faceSize - 1));
            const float bright = 130.0f + 125.0f * std::pow(dist01(rng), 2.5f);
            const size_t idx = static_cast<size_t>((y * faceSize + x) * 3);
            faceBuf[idx + 0] = static_cast<unsigned char>(std::min(255.0f, bright * 0.95f));
            faceBuf[idx + 1] = static_cast<unsigned char>(std::min(255.0f, bright * 0.98f));
            faceBuf[idx + 2] = static_cast<unsigned char>(std::min(255.0f, bright));
        }
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, 0, GL_SRGB8,
                     faceSize, faceSize, 0, GL_RGB, GL_UNSIGNED_BYTE, faceBuf.data());
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void Skybox::draw(const glm::mat4& view, const glm::mat4& proj) const {
    if (m_cubemapTex == 0 || m_vao == 0) {
        return;
    }

    GLint prevDepthFunc = GL_LESS;
    glGetIntegerv(GL_DEPTH_FUNC, &prevDepthFunc);

    // Skybox outputs z/w = 1.0 (far plane), so GL_LEQUAL passes only where no opaque geometry wrote depth.
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    m_shader.use();
    m_shader.setMat4("uView", view);
    m_shader.setMat4("uProj", proj);
    m_shader.setInt("uSkybox", 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_cubemapTex);
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    // Restore depth testing state for subsequent transparent passes.
    glDepthMask(GL_TRUE);
    glDepthFunc(static_cast<GLenum>(prevDepthFunc));
}

} // namespace solar
