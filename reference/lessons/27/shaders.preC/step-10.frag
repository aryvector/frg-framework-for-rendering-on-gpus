#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

void main()
{
    vec2 uv = v_uv * 3.0 - 1.0;                       // -1 to 2: the middle third is [0, 1]
    ivec2 size = textureSize(u_tex, 0);               // 8 by 8 for the checks' texture
    ivec2 t = ivec2(floor(uv * vec2(size)));          // the texel the coordinate lies in
    t = clamp(t, ivec2(0), size - 1);                 // clamp to edge: never outside the image
    out_color = texelFetch(u_tex, t, 0);
}
