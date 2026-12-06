//@@ step 8
#version 450

// One triangle over the whole viewport: corner k at (-1, -1), (3, -1), (-1, 3).
void main()
{
    const vec2 corner = vec2(float((gl_VertexIndex & 1) * 4 - 1), float((gl_VertexIndex >> 1) * 4 - 1));
    gl_Position = vec4(corner, 1.0, 1.0);
}
//@@ end
