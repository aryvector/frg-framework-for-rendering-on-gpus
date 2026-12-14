#version 450
// A colleague's half-size copy, the first step of a bloom chain: each pixel of the copy should be the average of the
// 2 by 2 texels of the original under it, with one linear sample. The picture drawn is half the texture's size.
// "Texel centres are at + 0.5, so I add half a texel to land on one."
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

void main()
{
    vec2 halfTexel = 0.5 / vec2(textureSize(u_tex, 0));
    out_color = texture(u_tex, v_uv + halfTexel);
}
