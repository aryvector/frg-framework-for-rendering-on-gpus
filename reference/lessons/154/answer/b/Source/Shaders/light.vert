//@@ step 18
#version 460

// One triangle over the whole view: vertices (-1, -1), (3, -1), (-1, 3).
void main()
{
    const vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position  = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
//@@ end
