#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

void main()
{
    ivec2 size = textureSize(u_tex, 0).yx;
    vec2 p = v_uv * vec2(size) - 0.5;                 // the position in texels, measured from texel centres
    vec2 base = floor(p);                             // the centre up and to the left of it
    vec2 f = p - base;                                // how far past that centre: 0 to 1 on each axis
    ivec2 i0 = clamp(ivec2(base), ivec2(0), size - 1);          // clamp to edge, both texels, both axes
    ivec2 i1 = clamp(ivec2(base) + 1, ivec2(0), size - 1);
    vec4 topLeft     = texelFetch(u_tex, ivec2(i0.x, i0.y), 0);
    vec4 topRight    = texelFetch(u_tex, ivec2(i1.x, i0.y), 0);
    vec4 bottomLeft  = texelFetch(u_tex, ivec2(i0.x, i1.y), 0);
    vec4 bottomRight = texelFetch(u_tex, ivec2(i1.x, i1.y), 0);
    vec4 top    = mix(topLeft, topRight, f.x);        // across, with the x weight
    vec4 bottom = mix(bottomLeft, bottomRight, f.x);
    out_color = mix(top, bottom, f.y);                // then down, with the y weight
}
