#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * RAII wrapper around an OpenGL shader program.
 * Logs compile and link diagnostics with file paths to stderr.
 */
class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    bool load(const std::string& vertPath, const std::string& fragPath);
    void use() const;

    void setMat4(const std::string& name, const glm::mat4& value) const;
    void setMat3(const std::string& name, const glm::mat3& value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setVec4(const std::string& name, const glm::vec4& value) const;
    void setFloat(const std::string& name, float value) const;
    void setInt(const std::string& name, int value) const;

    GLuint id() const { return m_programId; }

private:
    static GLuint compileStage(GLenum type, const std::string& source, const std::string& path);
    static std::string readTextFile(const std::string& path);

    GLuint m_programId = 0;
};

} // namespace solar
