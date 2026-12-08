#version 330 core

layout (location = 0) in vec3 aPos;

uniform mat4 uView;
uniform mat4 uProj;

out vec3 vTexDir;

void main() {
    vTexDir = aPos;
    // Strip translation from view matrix so the skybox stays infinitely distant
    mat4 rotView = mat4(mat3(uView));
    vec4 pos = uProj * rotView * vec4(aPos, 1.0);
    // Force depth to 1.0 (far plane) after perspective divide so skybox renders behind all geometry
    gl_Position = pos.xyww;
}
