#version 330 core

in vec3 debugColor;
out vec4 color;

void main() {
    vec2 uv = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(uv, uv);
    if(r2 > 1.0)
        discard;

    vec3 L = vec3(0.0, 0.0, 1.0);
    float k_a = 0.2; // ambient factor
    float k_d = 0.5; // diffuse factor
    float k_s = 0.7; // specular factor

    int alpha = 10;
    vec3 n = vec3(uv.x, -uv.y, sqrt(max(0.0, 1.0 - r2)));
    vec3 N = normalize(n);
    vec3 R = reflect(-L, N);
    float I_a = k_a;
    float I_d = k_d * dot(L, N);
    float I_s = k_s * pow(max(0.0, dot(R, vec3(0, 0, 1))), float(alpha));
    float I = I_a + I_d + I_s;

    // color = vec4(debugColor, 1.0);
    color = vec4(debugColor * I, 1.0);

}