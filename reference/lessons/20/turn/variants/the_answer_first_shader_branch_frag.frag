#version 450
// Lesson 20, Step 10, the first shader: two colours, chosen with an if.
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
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    vec3 colour;
    if (uv.x < 0.5)
        colour = vec3(1.0, 0.3, 0.1) * uv.y;            // the left half: warm, brighter downwards
    else
        colour = vec3(0.1, 0.4, 1.0) * (1.0 - uv.y);    // the right half: cool, brighter upwards
    out_color = vec4(colour, 1.0);
}
