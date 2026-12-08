#version 330 core
// Vertex shader for Blinn-Phong lit planets and moons.
// Transforms object-space positions to world/clip space and normals via uNormalMatrix.

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aTangent;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;
uniform mat3 uNormalMatrix; // transpose(inverse(mat3(uModel)))

out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vTexCoord;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vWorldPos = worldPos.xyz;
    // Transform normal by inverse-transpose of model upper 3x3 to preserve orthogonality under non-uniform scale.
    vNormal = normalize(uNormalMatrix * aNormal);
    vTexCoord = aTexCoord;
    gl_Position = uProj * uView * worldPos;
}
