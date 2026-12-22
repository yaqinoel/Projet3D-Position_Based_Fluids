#version 330 core

in vec3 debugColor;
out vec4 color;

void main() {
    vec2 uv = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(uv, uv);
    if(r2 > 1.0)
        discard;

    vec3 N = vec3(uv.x, -uv.y, sqrt(max(0.0, 1.0 - r2)));
    vec3 L = vec3(0.0, 0.0, 1.0);
    vec3 V = vec3(0, 0, 1);
    vec3 H = normalize(L + V);

    float k_a = 0.2; // ambient factor
    float k_d = 0.5; // diffuse factor
    float k_s = 0.7; // specular factor
    float alpha = 32.0;

    float I_a = k_a;
    float I_d = k_d * max(dot(L, N), 0.0);
    float I_s = k_s * pow(max(dot(N, H), 0.0), alpha);
    float I = I_a + I_d + I_s;

    // color = vec4(debugColor, 1.0);
    color = vec4(debugColor * I, 1.0);

}
