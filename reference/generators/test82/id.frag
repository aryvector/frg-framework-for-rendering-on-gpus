#version 450
// Lesson 82's test colour: red is the draw's number plus one, so the picture says which draw put each pixel there.
layout(location = 0) flat in uint id;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(id + 1u) / 255.0, 0.0, 0.0, 1.0); }
