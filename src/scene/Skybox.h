#pragma once

#include "core/Shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace solar {

/**
 * Starfield cubemap skybox rendered after all opaque geometry with GL_LEQUAL depth
 * test, depth writes disabled, and camera translation stripped from the view matrix.
 */
class Skybox {
public:
    Skybox() = default;
    /** Releases the cubemap texture, VAO, and VBO. */
    ~Skybox();

    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;

    /**
     * Loads 6 separate cubemap face images (+X, -X, +Y, -Y, +Z, -Z) into a GL_TEXTURE_CUBE_MAP.
     */
    bool loadCubemap(const std::vector<std::string>& facePaths);

    /**
     * Converts a 2D equirectangular starfield/Milky Way image into 6 square cubemap faces
     * of size `faceSize` x `faceSize` and uploads them as sRGB faces.
     */
    bool loadEquirectangular(const std::string& path, int faceSize = 512);

    /**
     * Generates a deterministic procedural starfield cubemap fallback when no asset is loaded.
     */
    void initProceduralStars(int faceSize = 512);

    /**
     * Draws the skybox cube at the far plane (pos.xyww) with GL_LEQUAL and depth writes off,
     * then restores the previous depth state.
     */
    void draw(const glm::mat4& view, const glm::mat4& proj) const;

    /** Returns true if a cubemap texture has been created and uploaded. */
    bool isReady() const { return m_cubemapTex != 0; }

private:
    /** Loads skybox shaders and uploads the unit cube VAO/VBO on first use. */
    bool initGeometryAndShader();
    /** Deletes owned OpenGL cubemap and cube vertex buffers. */
    void destroy();

    Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_cubemapTex = 0;
};

} // namespace solar
