#include "core/Shader.h"
#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>

namespace solar {

Shader::~Shader() {
    if (m_programId != 0) {
        glDeleteProgram(m_programId);
    }
}

Shader::Shader(Shader&& other) noexcept : m_programId(other.m_programId) {
    other.m_programId = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (m_programId != 0) {
            glDeleteProgram(m_programId);
        }
        m_programId = other.m_programId;
        other.m_programId = 0;
    }
    return *this;
}

std::string Shader::readTextFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Shader] Failed to open file: " << path << "\n";
        return {};
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

GLuint Shader::compileStage(GLenum type, const std::string& source, const std::string& path) {
    const GLuint shader = glCreateShader(type);
    const char* srcPtr = source.c_str();
    glShaderSource(shader, 1, &srcPtr, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string infoLog(static_cast<size_t>(logLength), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, infoLog.data());
        std::cerr << "[Shader] Compile error in '" << path << "':\n" << infoLog << "\n";
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool Shader::load(const std::string& vertPath, const std::string& fragPath) {
    const std::string vertSrc = readTextFile(vertPath);
    const std::string fragSrc = readTextFile(fragPath);
    if (vertSrc.empty() || fragSrc.empty()) {
        return false;
    }

    const GLuint vert = compileStage(GL_VERTEX_SHADER, vertSrc, vertPath);
    const GLuint frag = compileStage(GL_FRAGMENT_SHADER, fragSrc, fragPath);
    if (vert == 0 || frag == 0) {
        if (vert != 0) glDeleteShader(vert);
        if (frag != 0) glDeleteShader(frag);
        return false;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    // Individual shader objects are no longer needed once linked into the program.
    glDeleteShader(vert);
    glDeleteShader(frag);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string infoLog(static_cast<size_t>(logLength), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, infoLog.data());
        std::cerr << "[Shader] Link error (" << vertPath << " + " << fragPath << "):\n"
                  << infoLog << "\n";
        glDeleteProgram(program);
        return false;
    }

    if (m_programId != 0) {
        glDeleteProgram(m_programId);
    }
    m_programId = program;
    return true;
}

void Shader::use() const {
    glUseProgram(m_programId);
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
    const GLint loc = glGetUniformLocation(m_programId, name.c_str());
    if (loc != -1) {
        glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(value));
    }
}

void Shader::setMat3(const std::string& name, const glm::mat3& value) const {
    const GLint loc = glGetUniformLocation(m_programId, name.c_str());
    if (loc != -1) {
        glUniformMatrix3fv(loc, 1, GL_FALSE, glm::value_ptr(value));
    }
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    const GLint loc = glGetUniformLocation(m_programId, name.c_str());
    if (loc != -1) {
        glUniform3fv(loc, 1, glm::value_ptr(value));
    }
}

void Shader::setVec4(const std::string& name, const glm::vec4& value) const {
    const GLint loc = glGetUniformLocation(m_programId, name.c_str());
    if (loc != -1) {
        glUniform4fv(loc, 1, glm::value_ptr(value));
    }
}

void Shader::setFloat(const std::string& name, float value) const {
    const GLint loc = glGetUniformLocation(m_programId, name.c_str());
    if (loc != -1) {
        glUniform1f(loc, value);
    }
}

void Shader::setInt(const std::string& name, int value) const {
    const GLint loc = glGetUniformLocation(m_programId, name.c_str());
    if (loc != -1) {
        glUniform1i(loc, value);
    }
}

} // namespace solar
