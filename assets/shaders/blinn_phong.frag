#version 330 core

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
    vec3 H = normalize(L + V);

    // Diffuse texture is loaded as sRGB (converted to linear by hardware on sample)
    vec3 albedo = texture(uDiffuseMap, vTexCoord).rgb;
    float specMask = texture(uSpecularMap, vTexCoord).r;

    vec3 ambient = uAmbientStrength * albedo * uLightColor;

    float ndotl = dot(N, L);
    float diff = max(ndotl, 0.0);
    vec3 diffuse = diff * albedo * uLightColor;

    float spec = (diff > 0.0) ? pow(max(dot(N, H), 0.0), uShininess) : 0.0;
    vec3 specular = spec * specMask * uLightColor * 0.65;

    vec3 linearColor = ambient + diffuse + specular;

    // Blend city lights onto the unlit night hemisphere (e.g., Earth)
    if (uHasNightMap != 0) {
        float nightFactor = 1.0 - smoothstep(-0.18, 0.14, ndotl);
        vec3 nightLights = texture(uNightMap, vTexCoord).rgb * nightFactor * 1.45;
        linearColor += nightLights;
    }

    // Gamma encode from linear lighting space to display sRGB
    vec3 srgbColor = pow(max(linearColor, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(srgbColor, 1.0);
}
