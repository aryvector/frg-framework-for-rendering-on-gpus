//@@ step 10
#version 450
// One triangle over the whole target: corners (-1, -1), (-1, 3), (3, -1). uv runs from 0 to 1 across the target,
// (0, 0) at the top left.
layout(location = 0) out vec2 uv;

void main()
{
    const vec2 corner = vec2((gl_VertexIndex == 2) ? 3.0 : -1.0, (gl_VertexIndex == 1) ? 3.0 : -1.0);
    uv          = corner * 0.5 + 0.5;
    gl_Position = vec4(corner, 0.0, 1.0);
}
//@@ end
