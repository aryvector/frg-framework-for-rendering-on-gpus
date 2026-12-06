#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(vec3(gl_FragCoord.w), 1.0);   // 1 / w, as a grey
}
