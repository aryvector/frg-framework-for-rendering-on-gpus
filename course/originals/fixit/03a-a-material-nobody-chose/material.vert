#version 450
// material.vert - a colleague's vertex shader. Each triangle's material is the number its first vertex carries;
// the other two vertices carry whatever their neighbours need, which here is material 7.

vec2 positions[3] = vec2[](vec2(-0.9, -0.9), vec2(0.9, -0.9), vec2(-0.9, 0.9));
float materials[3] = float[](5.0, 7.0, 7.0);

layout(location = 0) out float v_material;

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
    v_material = materials[gl_VertexIndex];
}
