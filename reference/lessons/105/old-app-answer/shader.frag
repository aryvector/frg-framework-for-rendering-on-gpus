//@@ step 8
#version 450
// Lesson 105: alpha to coverage by hand. The plane behind keeps every sample it covers; the foliage keeps n of the four,
// n = round(alpha * 4), as the mask with its lowest n bits set. No discard: the samples it gives up keep the plane.
layout(location = 0) out vec4 o;

const vec3 kBack = vec3(0.1, 0.2, 0.8);
const vec3 kLeaf = vec3(0.2, 0.8, 0.2);
// Opaque within 12 pixels of the centre, fading to nothing at 20.
float Alpha() { return clamp((20.0 - distance(gl_FragCoord.xy, vec2(32.0))) / 8.0, 0.0, 1.0); }

void main()
{
    if (gl_PrimitiveID > 0)                                      // the plane behind: triangles 1 and 2
    {
        o = vec4(kBack, 1.0);
        gl_SampleMask[0] = gl_SampleMaskIn[0];                   // every path writes the mask: the samples it covers
        return;
    }
    const int n = int(round(Alpha() * 4.0));                     // 0 to 4 samples of the foliage
    o = vec4(kLeaf, 1.0);
    gl_SampleMask[0] = (1 << n) - 1;                             // the lowest n bits: a mask, not a count
}
//@@ end
