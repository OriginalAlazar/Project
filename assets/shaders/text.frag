#version 330 core

in vec2 vTexCoord;

uniform sampler2D uFontAtlas;
uniform vec4 uTextColor;

out vec4 FragColor;

void main() {
    float alpha = texture(uFontAtlas, vTexCoord).a;
    if (alpha < 0.05) {
        discard;
    }
    FragColor = vec4(uTextColor.rgb, uTextColor.a * alpha);
}
