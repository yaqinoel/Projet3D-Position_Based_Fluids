#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in float aDebugValue;

uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;
uniform float minDebugValue;
uniform float maxDebugValue;
uniform bool hasDebugValues;
uniform bool divergingColor;
uniform int viewportHeight;
uniform float particleRadius;

out vec3 debugColor;

void main() {
    vec4 viewPos = viewMatrix * vec4(aPosition, 1.0);
    gl_Position = projectionMatrix * viewPos;
    gl_PointSize = viewportHeight * projectionMatrix[1][1] * particleRadius / gl_Position.w;

    const vec3 neutralColor = vec3(0.75, 0.78, 0.81);
    if(!hasDebugValues) {
        debugColor = neutralColor;
        return;
    }
    if(isnan(aDebugValue) || isinf(aDebugValue)) {
        debugColor = vec3(1.0, 0.0, 1.0);
        return;
    }

    float range = maxDebugValue - minDebugValue;
    float fraction = range > 0.0 ? clamp((aDebugValue - minDebugValue) / range, 0.0, 1.0) : 0.5;
    const vec3 lowColor = vec3(0.25, 0.47, 0.93);
    if(divergingColor) {
        const vec3 highColor = vec3(0.97, 0.32, 0.20);
        debugColor = fraction < 0.5 ? mix(lowColor, neutralColor, 2.0 * fraction) : mix(neutralColor, highColor, 2.0 * fraction - 1.0);
    } else {
        const vec3 highColor = vec3(0.59, 0.96, 1.0);
        debugColor = mix(lowColor, highColor, fraction);
    }
}
