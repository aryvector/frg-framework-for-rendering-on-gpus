//@@ step 12
#version 450

layout(location = 0) out float outHeight;   // clip-space y: -1 at the top of the target, 1 at the bottom

// One triangle over the whole viewport: corner k at (-1, -1), (3, -1), (-1, 3).
void main()
{
    const vec2 corner = vec2(float((gl_VertexIndex & 1) * 4 - 1), float((gl_VertexIndex >> 1) * 4 - 1));
    outHeight   = corner.y;
    gl_Position = vec4(corner, 1.0, 1.0);
}
//@@ end
