#version 450
layout(location = 0) flat in float v_material;
layout(location = 0) out vec4 o_color;
void main() { o_color = vec4(v_material / 10.0, 0.0, 0.0, 1.0); }
