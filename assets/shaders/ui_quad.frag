#version 330 core
// Solid/translucent 2D rectangle fragment shader for HUD panels and buttons.

uniform vec4 uColor;

out vec4 FragColor;

void main() {
    FragColor = uColor;
}
