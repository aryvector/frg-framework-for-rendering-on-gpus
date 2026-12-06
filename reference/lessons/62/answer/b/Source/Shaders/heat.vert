//@@ step 21
#version 450
// The heat map: instance i < 56 is tile i's diamond, coloured by how full the tile is; instance 56 is the ramp's bar.
// Positions in pixels of a 512 x 512 layout, y down, as Vulkan's clip space is.
layout(std430, set = 0, binding = 0) readonly buffer Counts
{
    uint count[];
} counts;

layout(location = 0) out float t;   // where on the ramp: 0 an empty tile, 1 a full one

const vec2 kDiamond[6] = vec2[6](vec2(0, -28), vec2(28, 0), vec2(0, 28), vec2(0, -28), vec2(0, 28), vec2(-28, 0));
const vec2 kBar[6]     = vec2[6](vec2(32.5, 464), vec2(480.5, 464), vec2(480.5, 496),
                                 vec2(32.5, 464), vec2(480.5, 496), vec2(32.5, 496));

void main()
{
    vec2 p;
    if (gl_InstanceIndex < 56)
    {
        const vec2 centre = vec2(gl_InstanceIndex % 8, gl_InstanceIndex / 8) * 64.0 + 32.0;
        p = centre + kDiamond[gl_VertexIndex];
        t = float(counts.count[gl_InstanceIndex]) / 4096.0;
    }
    else
    {
        p = kBar[gl_VertexIndex];
        t = (p.x - 32.5) / 448.0;
    }
    gl_Position = vec4(p / 256.0 - 1.0, 0.0, 1.0);
}
//@@ end
