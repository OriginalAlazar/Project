#version 330 core
// Fragment shader for Earth's translucent cloud layer.

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform sampler2D uCloudsMap;

out vec4 FragColor;

void main() {
    vec4 cloudSample = texture(uCloudsMap, vTexCoord);
    vec3 N = normalize(vNormal);
    vec3 L = normalize(uLightPos - vWorldPos);

    // Smooth terminator transition so clouds darken naturally over Earth's night side.
    float day = smoothstep(-0.15, 0.25, dot(N, L));
    float shade = 0.06 + 0.94 * day;
    vec3 linearColor = cloudSample.rgb * uLightColor * shade;
    vec3 srgbColor = pow(max(linearColor, vec3(0.0)), vec3(1.0 / 2.2));

    // Reduce cloud opacity on the dark side so city lights remain clearly visible underneath.
    float alpha = cloudSample.a * (0.20 + 0.65 * day);
    FragColor = vec4(srgbColor, alpha);
}
