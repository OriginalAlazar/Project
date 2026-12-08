#version 330 core

uniform vec3 uOrbitColor;
uniform float uOrbitAlpha;

out vec4 FragColor;

void main() {
    FragColor = vec4(uOrbitColor, uOrbitAlpha);
}
