#version 330 core

in vec3 debugColor;

uniform float uNear;
uniform float uFar;
uniform float uDisplayMax;

layout(location = 0) out vec4 color;
layout(location = 1) out float outDepth;

float LinearizeDepth(float depth) {
    float z = depth * 2.0 - 1.0;
    return (2.0 * uNear * uFar) / (uFar + uNear - z * (uFar - uNear));
}

void main() {
    vec2 uv = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(uv, uv);
    if(r2 > 1.0)
        discard;

    // Depth test
    float dist = LinearizeDepth(gl_FragCoord.z);
    outDepth = dist;
    float d = clamp(dist / uDisplayMax, 0.0, 1.0);
    color = vec4(vec3(d) * debugColor, 1.0);
}
