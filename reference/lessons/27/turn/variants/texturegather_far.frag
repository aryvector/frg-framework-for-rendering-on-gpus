#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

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

// i mod n, from 0 to n - 1 for any i. Every % is on uint: GLSL leaves % undefined when an operand is negative.
int Repeat(int i, int n)
{
    int r = int(uint(abs(i)) % uint(n));              // |i| mod n, on unsigned values: defined for every texel number
    return (i < 0 && r != 0) ? n - r : r;             // counted back from the end for a negative i: -1 is n - 1
}

// Vulkan's mirrored repeat: (n - 1) - mirror((i mod 2n) - n), where mirror(a) is a for a >= 0 and -(1 + a) below.
int MirroredRepeat(int i, int n)
{
    int a = Repeat(i, 2 * n) - n;                     // -n to n - 1
    int mirrored = a >= 0 ? a : -(1 + a);             // 0 to n - 1, twice: n - 1 down to 0, then 0 up to n - 1
    return (n - 1) - mirrored;
}

void main()
{
    vec2 uv = v_uv * 3.0 - 1.0 - pc.u_time;           // -1 to 2 at time 0, scrolling one copy a second
    ivec2 size = textureSize(u_tex, 0);               // 8 by 8 for the first checks' texture, 6 by 4 for the second
    ivec2 t = ivec2(floor(uv * vec2(size)));          // the texel the coordinate lies in
    t.x = Repeat(t.x, size.x);                        // across: repeat
    t.y = MirroredRepeat(t.y, size.y);                // down: mirrored repeat
    out_color = textureGather(u_tex, uv, 0);
}
