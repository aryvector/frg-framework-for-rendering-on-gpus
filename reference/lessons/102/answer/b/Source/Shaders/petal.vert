//@@ step 16
#version 450
// The ground (petals 0): one triangle over the target. A ring: one instance a petal, 72 vertices each: 12 slices from
// the inner radius to the outer, two triangles a slice, the petal's width growing and shrinking as sin(pi t) along it.
layout(set = 0, binding = 0) uniform Slice
{
    vec4 colour;
    vec4 shape;   // petals, inner radius, outer radius, turn (radians)
} slice;

layout(push_constant) uniform Canvas
{
    vec2 centre;   // the target's centre, in pixels: half its width and height
} canvas;

const float kPi = 3.14159265;

void main()
{
    if (slice.shape.x == 0.0)
    {
        const vec2 corners[3] = vec2[](vec2(-1.0, -1.0), vec2(-1.0, 3.0), vec2(3.0, -1.0));
        gl_Position = vec4(corners[gl_VertexIndex], 0.0, 1.0);
        return;
    }
    // Slice s of the petal, and which of its quad's corners: (along, side), the two triangles (0, 1, 2) and (2, 1, 3).
    const ivec2 corners[6] = ivec2[](ivec2(0, -1), ivec2(0, 1), ivec2(1, -1), ivec2(1, -1), ivec2(0, 1), ivec2(1, 1));
    const int   s      = gl_VertexIndex / 6;
    const ivec2 corner = corners[gl_VertexIndex % 6];
    const float t      = float(s + corner.x) / 12.0;
    const float sector = 2.0 * kPi / slice.shape.x;
    const float r      = mix(slice.shape.y, slice.shape.z, t);
    const float halfWidth = 0.5 * sector * 0.92 * sin(kPi * t);   // the petal's half width, as an angle
    const float a      = slice.shape.w + sector * float(gl_InstanceIndex) + float(corner.y) * halfWidth;
    const vec2  p      = canvas.centre + r * vec2(sin(a), -cos(a));   // angle 0 points up, turning clockwise
    gl_Position = vec4(p / canvas.centre - 1.0, 0.0, 1.0);
}
//@@ end
