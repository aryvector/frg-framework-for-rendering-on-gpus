#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
void main()
{
    vec3 colour = (gl_ViewportIndex == 0) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);
    if (length(v_uv - 0.5) < 0.25) colour = vec3(1.0);
    out_color = vec4(colour, 1.0);
}
