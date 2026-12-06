#version 450
// Lesson 81's test colour: one colour, so only the depth test decides what passes.
layout(location = 0) out vec4 colour;
void main() { colour = vec4(1.0, 0.5, 0.0, 1.0); }
