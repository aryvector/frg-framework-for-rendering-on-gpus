#version 450
// sign.frag - a colleague's shader for a two-colour sign: warm on the left, cool on the right. It used to be an
// if; they rewrote it without a branch, as Lesson 12 suggests for two cheap sides.

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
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
    float x = gl_FragCoord.x / pc.u_resolution.x;   // 0 at the left edge, 1 at the right
    vec3 warm = vec3(0.95, 0.55, 0.20);
    vec3 cool = vec3(0.20, 0.45, 0.90);
    // was: if (x < 0.4) colour = warm; else colour = cool;
    vec3 colour = mix(warm, cool, step(0.4, x));
    out_color = vec4(colour, 1.0);
}
