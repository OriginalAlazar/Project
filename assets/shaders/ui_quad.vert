#version 330 core
// Orthographic 2D vertex shader scaling a unit [0, 1] quad to uRect (x, y, width, height).

layout (location = 0) in vec2 aPos;

uniform mat4 uProj;
uniform vec4 uRect;

void main() {
    vec2 pixelPos = uRect.xy + aPos * uRect.zw;
    gl_Position = uProj * vec4(pixelPos, 0.0, 1.0);
}
