#include "render/Renderer.h"
#include <glad/glad.h>

namespace solar {

void Renderer::setWireframe(bool enabled) {
    m_wireframe = enabled;
    glPolygonMode(GL_FRONT_AND_BACK, m_wireframe ? GL_LINE : GL_FILL);
}

} // namespace solar
