#version 300 es

precision mediump float;

in vec2 fragTexCoord;
out vec4 finalColor;
uniform sampler2D texture0;

void main() {
    const float pi = 3.14159;
    vec2 uv = fragTexCoord;
    uv.y += sin(10.0 * pi * uv.x + pi / 6.0) * 0.15;
    finalColor = texture(texture0, uv);
}
