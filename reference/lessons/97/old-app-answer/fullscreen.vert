//@@ step 10
#version 450
// The second pass covers the screen with one triangle, from the vertex's index alone: its corners at (-1, -1),
// (3, -1) and (-1, 3), so that the square from -1 to 1 lies inside it.
void main() {
    const vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);   // (0, 0), (2, 0), (0, 2)
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
//@@ end
