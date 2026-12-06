#version 450
// A colleague's icon shader: it draws one icon of the UI's atlas over the whole picture. The atlas, atlas.png, is 8 by 4
// texels: two icons of 4 by 4 side by side, a blue one on the left (four blues, darkest first) and an orange one on the
// right. This draws the blue one. "Linear filtering, so the icon scales smoothly to any size."
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_atlas;

const vec4 kIcon = vec4(0.0, 0.0, 0.5, 1.0);   // the blue icon's rectangle in the atlas: x, y, width, height

void main()
{
    vec2 uv = kIcon.xy + v_uv * kIcon.zw;      // v_uv runs 0 to 1 across the picture
    // Linear filtering reads the two texel centres either side of uv: kept half a texel inside the icon, both are the
    // icon's own (Lesson 27, Step 8).
    vec2 halfTexel = 0.5 / vec2(textureSize(u_atlas, 0));
    uv = clamp(uv, kIcon.xy + halfTexel, kIcon.xy + kIcon.zw - halfTexel);
    out_color = texture(u_atlas, uv);
}
