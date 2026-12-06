//@@ step 11
#version 450
// Three panels along the bottom of the picture, each 128 pixels square: three levels of the pyramid, the farthest
// depth of each texel as a brightness. A pixel outside every panel is left as it was.
layout(set = 0, binding = 2) uniform sampler2D pyramid;

layout(push_constant) uniform Panel { float firstLevel; } panel;

layout(location = 0) out vec4 outColour;

const vec3 kNear = vec3(0.05, 0.07, 0.15);
const vec3 kFar = vec3(1.0, 0.93, 0.75);
const vec3 kFrame = vec3(0.95, 0.65, 0.2);

void main()
{
    const vec2 pixel = gl_FragCoord.xy;
    for (int p = 0; p < 3; ++p)
    {
        const vec2 corner = vec2(32.0 + 160.0 * float(p), 372.0);
        const vec2 inPanel = pixel - corner;
        // A frame two pixels wide round the panel.
        if (all(greaterThanEqual(inPanel, vec2(-2.0))) && all(lessThan(inPanel, vec2(130.0))))
        {
            if (any(lessThan(inPanel, vec2(0.0))) || any(greaterThanEqual(inPanel, vec2(128.0))))
            {
                outColour = vec4(kFrame, 1.0);
                return;
            }
            const float depth = textureLod(pyramid, inPanel / 128.0, panel.firstLevel + 2.0 * float(p)).r;
            const float t = depth * depth * depth * depth;
            outColour = vec4(mix(kNear, kFar, t), 1.0);
            return;
        }
    }
    discard;
}
//@@ end
