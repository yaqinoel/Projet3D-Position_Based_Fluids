#version 330 core

uniform float particleRadius;
out vec4 color;

void main() {
    vec2 uv = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(uv, uv);
    if(r2 > 1.0)
        discard;

    float thickness = 2.0 * particleRadius * sqrt(1.0 - r2);
    float scaled = thickness / (8.0 * particleRadius);
    color = vec4(vec3(scaled), 1.0);
}
