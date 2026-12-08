#version 330 core
// Fragment shader for Saturn's alpha-blended rings with two-sided sunlight scattering.

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform sampler2D uDiffuseMap;

out vec4 FragColor;

void main() {
    vec4 texel = texture(uDiffuseMap, vTexCoord);
    // Skip fully transparent gap pixels (e.g., Cassini Division / inner edge).
    if (texel.a < 0.02) {
        discard;
    }

    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);
    // Rings scatter sunlight from both faces because backface culling is disabled.
    float lit = 0.45 + 0.55 * abs(dot(N, L));

    vec3 linearColor = texel.rgb * uLightColor * lit;
    vec3 srgbColor = pow(max(linearColor, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, texel.a);
}
