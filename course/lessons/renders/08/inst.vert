// inst.vert
#version 450

layout(location = 0) out vec3 v_color;

vec2 corners[3] = vec2[](vec2(0.0, -0.2), vec2(0.2, 0.2), vec2(-0.2, 0.2));

void main()
{
    // four copies side by side: instance 0 at the left
    float x = -0.75 + 0.5 * float(gl_InstanceIndex % 4);
    gl_Position = vec4(corners[gl_VertexIndex] + vec2(x, 0.0), 0.0, 1.0);
    // the instance number, as a grey: instance 0 is 1/20, instance 19 white
    v_color = vec3(float(gl_InstanceIndex + 1) / 20.0);
}
