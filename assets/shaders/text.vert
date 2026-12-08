#version 330 core
// Orthographic 2D vertex shader for bitmap font character quads.

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

uniform mat4 uProj;

out vec2 vTexCoord;

void main() {
    vTexCoord = aTexCoord;
    gl_Position = uProj * vec4(aPos, 0.0, 1.0);
}
