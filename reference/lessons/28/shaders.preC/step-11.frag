#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

void main()
{
    ivec2 size = textureSize(u_tex, 0);
    vec2 p = v_uv * vec2(size) - 0.5;                 // the position in texels, measured from texel centres
    vec2 base = floor(p);                             // the centre up and to the left of it
    vec2 f = p - base;                                // how far past that centre: 0 to 1 on each axis
    ivec2 i0 = clamp(ivec2(base), ivec2(0), size - 1);
    out_color = texelFetch(u_tex, i0, 0);             // for now, only that texel
}
