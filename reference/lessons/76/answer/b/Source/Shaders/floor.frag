//@@ step 16
#version 450
// A stained-glass floor going away to the horizon, under a sky, with a bar of the texture's levels. Each pixel works out
// the level of detail its floor wants (Lesson 29: the change of the texel position to the next pixel), and reads the
// texture at the larger of that and the finest level there is: no read goes below the levels that have memory.
layout(set = 0, binding = 0) uniform sampler2D glass;
layout(push_constant) uniform Residency
{
    float firstResident;   // the finest level with memory
    float levels;          // the texture's levels
} residency;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 colour;

const vec3 kHorizon  = vec3(0.86, 0.80, 0.70);
const vec3 kZenith   = vec3(0.22, 0.32, 0.52);
const vec3 kResident = vec3(0.98, 0.86, 0.45);   // a level with memory, in the bar
const vec3 kMissing  = vec3(0.16, 0.18, 0.26);   // a level without

// The floor's coordinate at this pixel: the texture repeated 0.4 times a unit of distance. Above the horizon the
// distance is held at 50, so every pixel has a coordinate and every quad has derivatives (Lesson 29, Step 8).
vec2 FloorUv(out float depth)
{
    const vec2 p = uv * 2.0 - 1.0;          // -1 to 1 across, and down from the top
    const float below = p.y + 0.6;          // how far below the horizon, which is at p.y = -0.6
    depth = 1.0 / max(below, 0.02);
    return vec2(p.x * depth, depth) * 0.4;
}

void main()
{
    float depth;
    const vec2 floorUv = FloorUv(depth);

    // The level this pixel wants: the larger change of its texel position, across or down, as a power of two.
    const vec2 texel = floorUv * vec2(textureSize(glass, 0));
    const float rho = max(length(dFdx(texel)), length(dFdy(texel)));
    const float wanted = log2(rho);
    // The level it gets: never finer than the finest level with memory.
    const vec3 seen = textureLod(glass, floorUv, max(wanted, residency.firstResident)).rgb;

    const float far = max(depth - 3.0, 0.0);                 // the floor nearer than 3 has no fog
    const float fog = 1.0 - exp(-0.004 * far * far);         // the far floor fades into the horizon
    const vec3 floorColour = mix(seen, kHorizon, fog);
    const vec3 sky = mix(kHorizon, kZenith, clamp(-(uv.y * 2.0 - 1.0 + 0.6) * 2.5, 0.0, 1.0));
    vec3 c = uv.y * 2.0 - 1.0 > -0.6 ? floorColour : sky;

    // The bar: one cell a level, level 0 on the left, lit when the level has memory.
    const vec2 pixel = gl_FragCoord.xy;
    const float cell = floor((pixel.x - 16.0) / 26.0);
    if (pixel.y >= 16.0 && pixel.y < 34.0 && cell >= 0.0 && cell < residency.levels && pixel.x - 16.0 - 26.0 * cell < 22.0)
        c = cell >= residency.firstResident ? kResident : kMissing;
    colour = vec4(c, 1.0);
}
//@@ end
