#version 450
// Each draw's red is its id + 1, so its pixels can be counted.
layout(location = 0) flat in uint id;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(id + 1u) / 255.0, 0.0, 0.0, 1.0); }
