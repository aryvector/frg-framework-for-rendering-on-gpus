#version 450
// crosshair.frag - a colleague's shader for a split-screen view: a white crosshair at the centre of each of two
// viewports, side by side, over the viewport's own colour. "Placed in each viewport's own pixels, from gl_FragCoord."
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC {
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec3 colour = (gl_ViewportIndex == 0) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);

    vec2 corner = vec2(float(gl_ViewportIndex) * pc.u_resolution.x * 0.5, 0.0);   // where this viewport starts
    vec2 local  = gl_FragCoord.xy - corner;                                 // this pixel, from that corner
    vec2 centre = vec2(pc.u_resolution.x * 0.25, pc.u_resolution.y * 0.5);  // a viewport's centre
    if (abs(local.x - centre.x) < 2.0 || abs(local.y - centre.y) < 2.0)
        colour = vec3(1.0);

    out_color = vec4(colour, 1.0);
}
