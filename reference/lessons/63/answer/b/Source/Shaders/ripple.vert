//@@ step 16
#version 450
// One triangle that covers the whole target: its corners at (-1, -1), (-1, 3) and (3, -1), counter-clockwise on the
// screen, so the default culling keeps it. Nothing is read: the corner comes from the vertex's index.
void main()
{
    const vec2 corners[3] = vec2[](vec2(-1.0, -1.0), vec2(-1.0, 3.0), vec2(3.0, -1.0));
    gl_Position = vec4(corners[gl_VertexIndex], 0.0, 1.0);
}
//@@ end
