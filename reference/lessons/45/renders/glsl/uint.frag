#version 450
// An integer colour: 10 for sample 0, 20 for sample 1, and so on.
layout(location = 0) out uint value;
void main() { value = uint(gl_SampleID + 1) * 10u; }
