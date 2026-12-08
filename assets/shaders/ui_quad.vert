#version 330 core

layout (location = 0) in vec2 aPos;

uniform mat4 uProj;
uniform vec4 uRect; // x, y, width, height in screen pixels

void main() {
    vec2 pixelPos = uRect.xy + aPos * uRect.zw;
    gl_Position = uProj * vec4(pixelPos, 0.0, 1.0);
}
