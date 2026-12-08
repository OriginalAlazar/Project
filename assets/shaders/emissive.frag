#version 330 core
// Unlit emissive fragment shader for the Sun: outputs self-illuminated sRGB surface texture.

in vec2 vTexCoord;

uniform sampler2D uDiffuseMap;
uniform vec3 uLightColor;

out vec4 FragColor;

void main() {
    vec3 emissive = texture(uDiffuseMap, vTexCoord).rgb * uLightColor;
    // Gamma encode linear emissive radiance to sRGB output.
    vec3 srgbColor = pow(max(emissive, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, 1.0);
}
