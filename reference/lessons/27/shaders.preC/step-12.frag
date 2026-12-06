#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

// i mod n, from 0 to n - 1 for any i. % is given no negative number: GLSL leaves that undefined, and so does
// Vulkan 1.3 (Vulkan 1.4 calls the result poison).
int Repeat(int i, int n)
{
    int r = abs(i) % n;                               // both 0 or more for any texel number: defined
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
    vec2 uv = v_uv * 3.0 - 1.0;                       // -1 to 2: the middle third is [0, 1]
    ivec2 size = textureSize(u_tex, 0);               // 8 by 8 for the checks' texture
    ivec2 t = ivec2(floor(uv * vec2(size)));          // the texel the coordinate lies in
    t.x = Repeat(t.x, size.x);                        // across: repeat
    t.y = MirroredRepeat(t.y, size.y);                // down: mirrored repeat
    out_color = texelFetch(u_tex, t, 0);
}
