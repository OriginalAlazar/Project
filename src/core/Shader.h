#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

namespace solar {

/**
 * Move-only RAII wrapper around an OpenGL shader program.
 * Compiles vertex/fragment stages, links the program, logs errors with file paths,
 * and exposes typed uniform setters.
 */
class Shader {
public:
    Shader() = default;
    /** Releases the owned OpenGL program object via glDeleteProgram. */
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    /**
     * Reads, compiles, and links vertex and fragment GLSL files into a shader program.
     * On failure, preserves any previously loaded program and returns false.
     */
    bool load(const std::string& vertPath, const std::string& fragPath);

    /** Binds this shader program for subsequent draw calls via glUseProgram. */
    void use() const;

    /** Uploads a 4x4 transformation matrix uniform. */
    void setMat4(const std::string& name, const glm::mat4& value) const;
    /** Uploads a 3x3 matrix uniform (e.g., uNormalMatrix). */
    void setMat3(const std::string& name, const glm::mat3& value) const;
    /** Uploads a 3-component vector uniform. */
    void setVec3(const std::string& name, const glm::vec3& value) const;
    /** Uploads a 4-component vector uniform. */
    void setVec4(const std::string& name, const glm::vec4& value) const;
    /** Uploads a scalar float uniform. */
    void setFloat(const std::string& name, float value) const;
    /** Uploads a scalar integer or sampler-unit uniform. */
    void setInt(const std::string& name, int value) const;

    /** Returns the raw OpenGL program handle (0 if uninitialized). */
    GLuint id() const { return m_programId; }

private:
    /** Compiles a single GLSL stage and logs compiler diagnostics on failure. */
    static GLuint compileStage(GLenum type, const std::string& source, const std::string& path);
    /** Loads an entire shader source file into a string. */
    static std::string readTextFile(const std::string& path);

    GLuint m_programId = 0;
};

} // namespace solar
