#version 450
layout(location = 0) in vec4 n;
layout(location = 0) out vec4 c;
layout(set = 0, binding = 0) uniform U { vec4 tint; } u;
layout(push_constant) uniform P { vec4 add; } p;
void main() { c = n * u.tint + p.add; }
