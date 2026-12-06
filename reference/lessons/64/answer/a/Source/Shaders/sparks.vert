//@@ step 13
#version 450
//@@ step 13 until 14
// The points. Vertex kCapacity + t is slot t of the list the frame wrote, one pixel of the strip at the bottom: white
// if the slot holds a spark and is below the count, red if it holds one past the count, nothing if no spark was
// written there. Vertices below kCapacity draw nothing yet: they become the sparks.
//@@ step 14
// The points. Vertex i below kCapacity is spark i of the list the frame wrote: a disc 5 pixels across, coloured by its
// age, drawn if i is below the list's count. Vertex kCapacity + t is slot t of the same list, one pixel of the strip at
// the bottom: white if the slot holds a spark and is below the count, red if it holds one past the count, nothing if no
// spark was written there.
//@@ step 13

struct Spark
{
    ivec2 position;
    ivec2 velocity;
    uint  age;
    uint  life;
    uint  unused0;
    uint  unused1;
};

layout(set = 0, binding = 1, std430) readonly buffer WrittenList
{
    uint  count;
    uint  unused[3];
    Spark spark[];
} list;

layout(push_constant) uniform Target
{
    vec2 size;   // the target's width and height, in pixels
} target;

layout(location = 0) out vec3 colour;
//@@ step 14
layout(location = 1) flat out uint disc;
//@@ step 13

const uint kCapacity = 4096u;
//@@ step 14
const float kSpark   = 5.0;   // pixels across: odd, so that no pixel's centre is on a point's edge

// Hot to cold: an eighth of a spark's life each, as 8-bit values.
const vec3 kAge[8] = vec3[](vec3(255, 236, 190), vec3(255, 200, 110), vec3(250, 160, 60), vec3(230, 116, 32),
                            vec3(190, 76, 20), vec3(140, 46, 14), vec3(96, 26, 10), vec3(60, 14, 8));
//@@ step 13

void Place(vec2 pixel, float size)
{
    // The middle of the pixel, in clip coordinates.
    gl_Position  = vec4((pixel + 0.5) / target.size * 2.0 - 1.0, 0.0, 1.0);
    gl_PointSize = size;
}

void Nothing()
{
    gl_Position  = vec4(-2.0, -2.0, 0.0, 1.0);   // outside the clip volume: the point is discarded
    gl_PointSize = 1.0;
    colour = vec3(0.0);
//@@ step 14
    disc = 0u;
//@@ step 13
}

void main()
{
    const uint i = uint(gl_VertexIndex);
//@@ step 13 until 14
    if (i < kCapacity) { Nothing(); return; }   // the sparks: Step 14
//@@ step 14
    if (i < kCapacity)
    {
        if (i >= min(list.count, kCapacity)) { Nothing(); return; }
        const Spark s = list.spark[i];
        Place(vec2(s.position >> 4), kSpark);
        colour = kAge[min(s.age * 8u / s.life, 7u)] / 255.0;
        disc = 1u;
        return;
    }
//@@ step 13
    const uint t = i - kCapacity;
    if (list.spark[t].life == 0u) { Nothing(); return; }
    const uint width = uint(target.size.x);
    Place(vec2(t % width, target.size.y - float((kCapacity + width - 1u) / width) + float(t / width)), 1.0);
    colour = t < list.count ? vec3(1.0) : vec3(1.0, 0.0, 0.0);
//@@ step 14
    disc = 0u;
//@@ step 13
}
//@@ end
