#version 330 core
// Fragment shader for translucent orbital path rings.

uniform vec3 uOrbitColor;
uniform float uOrbitAlpha;

out vec4 FragColor;

void main() {
    FragColor = vec4(uOrbitColor, uOrbitAlpha);
}
