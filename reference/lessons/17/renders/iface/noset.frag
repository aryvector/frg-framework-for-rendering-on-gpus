#version 450
layout(binding = 2) uniform sampler2D noSet;
layout(location = 0) out vec4 c;
void main() { c = texture(noSet, vec2(0.5)); }
