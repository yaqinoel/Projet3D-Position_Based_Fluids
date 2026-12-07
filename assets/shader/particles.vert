#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in float aDebugValue;

uniform mat4 viewProjection;
uniform float minDebugValue;
uniform float maxDebugValue;
uniform bool hasDebugValues;
uniform bool magnitudeScale;
uniform bool centeredScale;
const int colorCount = 5;
uniform vec3 debugColors[colorCount];
uniform vec3 missingDebugColor;
uniform vec3 invalidDebugColor;

out vec3 debugColor;

void main() {
    gl_Position = viewProjection * vec4(aPosition, 1.0);
    gl_PointSize = 12.0;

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
