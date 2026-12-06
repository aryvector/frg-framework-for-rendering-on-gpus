#version 450
// The texture three times across and down: uv runs from -1 to 2, so the middle copy is [0, 1].
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
void main() {
    vec2 uv = v_uv * 3.0 - 1.0;
    out_color = texture(u_tex, uv);
}
