#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
void main()
{
    vec3 colour = (gl_ViewportIndex == 0) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);
    vec2 viewport = vec2(160.0, 200.0);                 // the size written in, not read from pc.u_resolution
    vec2 pixel = v_uv * viewport;
    if (length(pixel - 0.5 * viewport) < 40.0) colour = vec3(1.0);
    out_color = vec4(colour, 1.0);
}
