#version 330 core
// Blinn-Phong fragment shader for instanced rocky asteroids.

in vec3 vWorldPos;
in vec3 vNormal;

uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform vec3 uViewPos;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 H = normalize(L + V);

    vec3 albedo = vec3(0.32, 0.29, 0.26); // Matte silicate rock base color in linear space.
    vec3 ambient = 0.05 * albedo * uLightColor;
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * albedo * uLightColor;
    float spec = (diff > 0.0) ? pow(max(dot(N, H), 0.0), 16.0) : 0.0;
    vec3 specular = spec * 0.08 * uLightColor;

    vec3 linearColor = ambient + diffuse + specular;
    vec3 srgbColor = pow(max(linearColor, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, 1.0);
}
