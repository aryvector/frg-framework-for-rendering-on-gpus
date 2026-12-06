//@@ step 19
#version 460

// One ring around each spark in the third panel, instance i around spark i: 64 segments, two triangles each, from
// kRadius - kHalfWidth to kRadius + kHalfWidth pixels. kRadius is two standard deviations of the filter unguided: five
// passes of the B3-spline, each of variance gap^2 along x, add up to 1 + 4 + 16 + 64 + 256 = 341.
layout(set = 0, binding = 0, std140) uniform View
{
    mat4 viewProjection;
    mat4 inverseViewProjection;
    vec4 eye;
    vec4 sparks[4];   // each spark's pixel in a panel
    uint frame;
    uint seed;
} view;

const float kRadius = 2.0 * sqrt(341.0);
const float kHalfWidth = 1.0;
const vec2  kPicture = vec2(768.0, 256.0);   // the picture's size: three panels of 256
const float kPanel = 512.0;                  // where the third panel starts

void main()
{
    const int   segment = gl_VertexIndex / 6;
    const int   corner  = gl_VertexIndex % 6;
    // The quad's corners: (segment or segment + 1, inner or outer).
    const int   along = (corner == 1 || corner == 2 || corner == 4) ? 1 : 0;
    const int   outer = (corner == 2 || corner == 4 || corner == 5) ? 1 : 0;
    const float angle = 6.28318530718 * float(segment + along) / 64.0;
    const float r = kRadius + (outer == 1 ? kHalfWidth : -kHalfWidth);
    // The spark's pixel centre, then the ring around it, in the picture's pixels.
    const vec2 centre = view.sparks[gl_InstanceIndex].xy + vec2(kPanel, 0.0) + 0.5;
    const vec2 at = centre + r * vec2(cos(angle), sin(angle));
    gl_Position = vec4(at / kPicture * 2.0 - 1.0, 0.0, 1.0);
}
