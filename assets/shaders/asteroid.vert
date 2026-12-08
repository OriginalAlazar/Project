#version 330 core
// Instanced vertex shader for the 2,200-rock asteroid belt.
// Reads a per-instance mat4 across attribute locations 4..7 and scales orbit distance/size dynamically.

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in mat4 aInstanceMatrix; // Occupies locations 4, 5, 6, 7

uniform mat4 uView;
uniform mat4 uProj;
uniform mat4 uBeltSpin;
uniform float uDistanceScale = 1.0;
uniform float uSizeScale = 1.0;

out vec3 vWorldPos;
out vec3 vNormal;

void main() {
    // Scale only the translation column by uDistanceScale so asteroids track Mars/Jupiter
    // scale changes without resizing individual rocks.
    mat4 scaledInstance = aInstanceMatrix;
    scaledInstance[3].xyz *= uDistanceScale;

    mat4 model = uBeltSpin * scaledInstance;
    vec4 worldPos = model * vec4(aPos * uSizeScale, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = normalize(mat3(transpose(inverse(model))) * aNormal);
    gl_Position = uProj * uView * worldPos;
}
