#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in float aDebugValue;

uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;
uniform float minDebugValue;
uniform float maxDebugValue;
uniform bool hasDebugValues;
uniform int viewportHeight;
uniform float particleRadius;
uniform bool magnitudeScale;
uniform bool centeredScale;
const int colorCount = 5;
uniform vec3 debugColors[colorCount];
uniform vec3 missingDebugColor;
uniform vec3 invalidDebugColor;

out vec3 debugColor;

void main() {
    vec4 viewPos = viewMatrix * vec4(aPosition, 1.0);
    gl_Position = projectionMatrix * viewPos;
    gl_PointSize = viewportHeight * projectionMatrix[1][1] * particleRadius / gl_Position.w;

    if (!hasDebugValues) {
        debugColor = missingDebugColor;
        return;
    }
    if (isnan(aDebugValue) || isinf(aDebugValue)) {
        debugColor = invalidDebugColor;
        return;
    }

    float range = maxDebugValue - minDebugValue;
    float fraction = range > 0.0
        ? clamp((aDebugValue - minDebugValue) / range, 0.0, 1.0)
        : 0.5;

//    debugColor = minDebugValue >  2.00 ? vec3(1.0f, 0.0f, 0.0f) : vec3(0.0f, 1.0f, 1.0f);

    // spread small magnitudes and deviations around the reference value
    if (centeredScale) {
        float centered = 2.0 * fraction - 1.0;
        fraction = 0.5 + 0.5 * sign(centered) * sqrt(abs(centered));
    } else if (magnitudeScale) {
        fraction = sqrt(fraction);
    }

    // interpolate the two color stops that bracket the value
    float colorIndex = fraction * float(colorCount - 1);
    int segment = min(int(colorIndex), colorCount - 2);
    debugColor = mix(debugColors[segment], debugColors[segment + 1], colorIndex - float(segment));
}
