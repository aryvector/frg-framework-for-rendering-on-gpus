#version 450
// material.frag - a colleague's fragment shader: looks the triangle's material up in a small palette.

layout(location = 0) flat in float v_material;
layout(location = 0) out vec4 out_color;

void main()
{
    int material = int(v_material);
    vec3 palette[8] = vec3[](vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0),
                             vec3(1.0, 0.5, 0.0),     // 5: orange, the brick
                             vec3(1.0, 0.0, 1.0),     // 6: not a material: magenta, so it shows
                             vec3(0.0, 0.6, 0.6));    // 7: teal, the tiles
    out_color = vec4(palette[clamp(material, 0, 7)], 1.0);
}
