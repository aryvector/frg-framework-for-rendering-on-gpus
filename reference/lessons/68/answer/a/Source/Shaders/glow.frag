//@@ step 11
#version 450
// The second pass: the sign from level 0 of the chain, and its glow, levels 1 to widest added together, each read
// softly: four reads half a texel of that level apart, which together weigh a 3 x 3 block of its texels 1, 2, 1.
layout(set = 0, binding = 1) uniform sampler2D chain;
layout(push_constant) uniform Glow
{
    float strength;   // 0: no glow
    float widest;     // the coarsest level read
} glow;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 colour;

vec3 Soft(int level)
{
    const vec2 half_texel = 0.5 / vec2(textureSize(chain, level));
    const float lod = float(level);
    return 0.25 * (textureLod(chain, uv + vec2(-half_texel.x, -half_texel.y), lod).rgb +
                   textureLod(chain, uv + vec2(half_texel.x, -half_texel.y), lod).rgb +
                   textureLod(chain, uv + vec2(-half_texel.x, half_texel.y), lod).rgb +
                   textureLod(chain, uv + vec2(half_texel.x, half_texel.y), lod).rgb);
}

void main()
{
    vec3 light = textureLod(chain, uv, 0.0).rgb;
    vec3 halo = vec3(0.0);
    for (int level = 1; level <= int(glow.widest); ++level)
        halo += Soft(level);
    light += glow.strength * halo;
    colour = vec4(1.0 - exp(-light), 1.0);   // bright light towards 1, never past it
}
//@@ end
