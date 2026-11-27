#version 100

precision mediump float;

varying vec2 fragTexCoord;
uniform sampler2D texture0;

void main() {
    const float pi = 3.14159;
    vec2 uv = fragTexCoord;
    uv.y += sin(10.0 * pi * uv.x + pi / 6.0) * 0.15;
    gl_FragColor = texture2D(texture0, uv);
}
