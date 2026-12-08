#pragma once

#include "util/SphereGenerator.h"
#include <glad/glad.h>
#include <vector>

namespace solar {

/**
 * Move-only RAII owner of VAO, VBO, and EBO with the agreed vertex attribute layout:
 * 0: position (vec3), 1: normal (vec3), 2: uv (vec2), 3: tangent (vec3).
 */
class Mesh {
public:
    Mesh() = default;
    /** Releases owned GPU buffer and vertex-array objects. */
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    /**
     * Uploads vertex and index buffers to the GPU and configures attribute pointers 0..3.
     */
    void upload(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);

    /** Issues a single indexed glDrawElements(GL_TRIANGLES, ...) draw call. */
    void draw() const;

    /** Issues glDrawElementsInstanced for instanced geometry such as the asteroid belt. */
    void drawInstanced(GLsizei instanceCount) const;

    /** Returns the VAO handle (used by AsteroidBelt to attach per-instance attributes). */
    GLuint vao() const { return m_vao; }
    /** Returns the number of uploaded element indices. */
    GLsizei indexCount() const { return m_indexCount; }

private:
    /** Frees the VAO, VBO, and EBO if allocated. */
    void destroy();

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLsizei m_indexCount = 0;
};

} // namespace solar
