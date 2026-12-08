#version 330 core
// Fragment shader implementing linear-space Blinn-Phong shading, ocean specular masking,
// Earth day/night city-light terminator blending, and sRGB gamma encoding.

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform vec3 uViewPos;

uniform sampler2D uDiffuseMap;
uniform sampler2D uSpecularMap;
uniform sampler2D uNightMap;
uniform int uHasNightMap = 0;

uniform float uShininess = 32.0;
uniform float uAmbientStrength = 0.05;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);
    vec3 V = normalize(uViewPos - vWorldPos);
    // Blinn-Phong half-vector halfway between light and view directions.
    vec3 H = normalize(L + V);

    // Diffuse texture is loaded as GL_SRGB8, so hardware linearizes RGB on fetch.
    vec3 albedo = texture(uDiffuseMap, vTexCoord).rgb;
    // Linear specular mask restricts sharp highlights to oceans (e.g., Earth).
    float specMask = texture(uSpecularMap, vTexCoord).r;

    vec3 ambient = uAmbientStrength * albedo * uLightColor;

    float ndotl = dot(N, L);
    float diff = max(ndotl, 0.0);
    vec3 diffuse = diff * albedo * uLightColor;

    // Gate specular term on lit faces (diff > 0) to prevent bleeding onto night hemispheres.
    float spec = (diff > 0.0) ? pow(max(dot(N, H), 0.0), uShininess) : 0.0;
    vec3 specular = spec * specMask * uLightColor * 0.65;

    vec3 linearColor = ambient + diffuse + specular;

    // Smoothly blend night-side city lights across the day/night terminator when available.
    if (uHasNightMap != 0) {
        float nightFactor = 1.0 - smoothstep(-0.18, 0.14, ndotl);
        vec3 nightLights = texture(uNightMap, vTexCoord).rgb * nightFactor * 1.45;
        linearColor += nightLights;
    }

    // Gamma encode from linear lighting space to display sRGB (1 / 2.2).
    vec3 srgbColor = pow(max(linearColor, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, 1.0);
}
