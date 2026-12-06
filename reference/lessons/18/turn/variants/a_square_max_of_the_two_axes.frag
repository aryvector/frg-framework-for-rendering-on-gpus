#version 450
// Lesson 18, Step 9: a white disc at the centre of each viewport, measured in the viewport's own pixels.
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
    // which viewport: shadertool's vertex shader wrote the index, the fragment shader reads it
    vec3 colour = (gl_ViewportIndex == 0) ? vec3(1.0, 0.5, 0.0) : vec3(0.0, 0.5, 1.0);

    // v_uv runs 0 to 1 across this viewport, whichever it is; two side by side: each half as wide
    vec2 viewport = vec2(pc.u_resolution.x * 0.5, pc.u_resolution.y);
    vec2 pixel = v_uv * viewport;                       // this fragment, in the viewport's own pixels
    if (max(abs(pixel.x - 0.5 * viewport.x), abs(pixel.y - 0.5 * viewport.y)) < 40.0)          // a disc of radius 40 pixels at the viewport's centre
        colour = vec3(1.0);

    out_color = vec4(colour, 1.0);
}
