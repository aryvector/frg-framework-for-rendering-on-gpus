//@@ step 15
#version 450
// One triangle over the whole target: (-1, -1), (3, -1), (-1, 3).

void main()
{
    const vec2 corner = vec2((gl_VertexIndex & 1) * 4 - 1, (gl_VertexIndex >> 1) * 4 - 1);
    gl_Position = vec4(corner, 0.0, 1.0);
}
//@@ end
