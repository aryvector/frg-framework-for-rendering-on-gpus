//@@ step 9
#version 450
// Harbour: each boat a square round its sphere on the map, seen from above; boat 0 drawn last, on top.
struct Boat
{
    vec3  centre;
    float radius;
};
layout(std430, set = 0, binding = 0) readonly buffer Boats
{
    Boat boats[];
};
layout(std430, set = 0, binding = 1) readonly buffer Verdicts
{
    uint verdicts[];
};

layout(location = 0) out vec2 vCorner;
layout(location = 1) flat out uint vVerdict;

const uint kBoats = 200u;
const vec2 kCorners[6] = vec2[6](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(1.0, 1.0),
                                 vec2(-1.0, -1.0), vec2(1.0, 1.0), vec2(-1.0, 1.0));

void main()
{
    uint boat = kBoats - 1u - uint(gl_InstanceIndex);
    Boat b = boats[boat];
    float size = max(b.radius, 0.5);   // at least 3.2 pixels
    vec2 map = b.centre.xz + kCorners[gl_VertexIndex] * size;
    gl_Position = vec4(map / 40.0, 0.0, 1.0);
    vCorner = kCorners[gl_VertexIndex];
    vVerdict = verdicts[boat];
}
//@@ end
