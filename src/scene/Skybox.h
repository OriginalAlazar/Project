#pragma once

#include "core/Shader.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace solar {

/**
 * Starfield cubemap skybox rendered after opaque geometry with GL_LEQUAL depth
 * and depth writes disabled (Week 2 ownership: Person D).
 */
class Skybox {
public:
    Skybox() = default;
    ~Skybox();

    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;

    bool loadCubemap(const std::vector<std::string>& facePaths);
    bool loadEquirectangular(const std::string& path, int faceSize = 512);
    void initProceduralStars(int faceSize = 512);

    void draw(const glm::mat4& view, const glm::mat4& proj) const;
    bool isReady() const { return m_cubemapTex != 0; }

private:
    bool initGeometryAndShader();
    void destroy();

    Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_cubemapTex = 0;
};

} // namespace solar
