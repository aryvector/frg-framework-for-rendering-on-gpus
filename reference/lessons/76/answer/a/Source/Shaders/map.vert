//@@ step 10
#version 450
// One triangle over the whole target, corners (-1, -1), (-1, 3), (3, -1); uv is 0 to 1 across the target, (0, 0) at
// the top left: the map's coordinates, the whole map on the target.
layout(location = 0) out vec2 uv;

void main()
{
    const vec2 corners[3] = vec2[](vec2(-1.0, -1.0), vec2(-1.0, 3.0), vec2(3.0, -1.0));
    uv = corners[gl_VertexIndex] * 0.5 + 0.5;
    gl_Position = vec4(corners[gl_VertexIndex], 0.0, 1.0);
}
//@@ end
