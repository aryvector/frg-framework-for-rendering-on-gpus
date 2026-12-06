//@@ step 11
#version 450
// One triangle over the whole target, corners (-1, -1), (-1, 3), (3, -1): every pixel gets one fragment.
void main()
{
    const vec2 corners[3] = vec2[](vec2(-1.0, -1.0), vec2(-1.0, 3.0), vec2(3.0, -1.0));
    gl_Position = vec4(corners[gl_VertexIndex], 0.0, 1.0);
}
//@@ end
