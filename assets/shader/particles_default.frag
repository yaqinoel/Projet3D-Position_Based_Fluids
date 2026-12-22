#version 330 core

in vec3 debugColor;
out vec4 color;

void main() {
    vec2 uv = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(uv, uv);
    if(r2 > 1.0)
        discard;

    // color = vec4(debugColor, 1.0);
    color = vec4(debugColor, 1.0);
}
