#version 330 core
// Fragment shader for the starfield cubemap skybox.

in vec3 vTexDir;

uniform samplerCube uSkybox;

out vec4 FragColor;

void main() {
    vec3 color = texture(uSkybox, vTexDir).rgb;
    // Cubemap faces store GL_SRGB8; gamma-encode back to display sRGB.
    vec3 srgbColor = pow(max(color, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, 1.0);
}
