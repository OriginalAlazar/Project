#version 330 core

in vec2 vTexCoord;

uniform sampler2D uDiffuseMap;
uniform vec3 uLightColor;

out vec4 FragColor;

void main() {
    vec3 emissive = texture(uDiffuseMap, vTexCoord).rgb * uLightColor;
    vec3 srgbColor = pow(max(emissive, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, 1.0);
}
