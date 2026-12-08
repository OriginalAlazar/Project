#version 330 core

in vec3 vTexDir;

uniform samplerCube uSkybox;

out vec4 FragColor;

void main() {
    vec3 color = texture(uSkybox, vTexDir).rgb;
    vec3 srgbColor = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, 1.0);
}
