//@@ step 9
#version 450
// Harbour: a disc in the colour of the boat's verdict, with a darker rim.
layout(location = 0) in vec2 vCorner;
layout(location = 1) flat in uint vVerdict;
layout(location = 0) out vec4 colour;

const vec3 kColours[7] = vec3[7](
    vec3(0.392, 0.455, 0.545),   // unchecked, 64748B
    vec3(0.290, 0.871, 0.502),   // kept, as it should be: 4ADE80
    vec3(0.278, 0.333, 0.412),   // culled, as it should be: 475569
    vec3(0.961, 0.620, 0.043),   // too near a plane to say: F59E0B
    vec3(0.937, 0.267, 0.267),   // missing: EF4444
    vec3(0.992, 0.878, 0.278),   // kept though culled: FDE047
    vec3(0.851, 0.275, 0.937));  // kept more than once: D946EF

void main()
{
    float d = length(vCorner);
    if (d > 1.0)
        discard;
    vec3 c = kColours[min(vVerdict, 6u)];
    colour = vec4(d > 0.75 ? c * 0.55 : c, 1.0);
}
//@@ end
