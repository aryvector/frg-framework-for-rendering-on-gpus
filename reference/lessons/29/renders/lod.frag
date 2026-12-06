#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
vec2 FloorUv() {
    vec2 p = v_uv * 2.0 - 1.0;
    float below = p.y + 0.1;
    float depth = 1.0 / max(below, 0.02);
    return vec2(p.x * depth, depth) * 0.25;
}
void main() {
    vec2 uv = FloorUv();
    vec2 size = vec2(textureSize(u_tex, 0));
    vec2 dx = dFdx(uv * size), dy = dFdy(uv * size);
    float iso = log2(max(length(dx), length(dy)));
    float mx = log2(max(max(abs(dx.x), abs(dx.y)), max(abs(dy.x), abs(dy.y))));
    float gpu = textureQueryLod(u_tex, uv).y;
    out_color = vec4(0.5 + (gpu - iso) * 4.0, 0.5 + (gpu - mx) * 4.0, gpu / 8.0 + 0.5, 1.0);
}
