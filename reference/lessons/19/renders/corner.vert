#version 450
// shadertool's triangle with its two far corners at CORNER (shadertool's own has them at 3): CORNER is replaced by a number before the draw.
void main() {
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2) * ((CORNER + 1.0) / 4.0);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
