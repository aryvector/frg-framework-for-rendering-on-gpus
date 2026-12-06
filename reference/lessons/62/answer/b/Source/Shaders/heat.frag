//@@ step 21
#version 450
// The ramp: the two stops around t, mixed in linear light. The attachment is _SRGB: it encodes what is written.
layout(push_constant) uniform Ramp
{
    vec4 stops[5];   // in linear light, at t = 0, 1/4, 1/2, 3/4, 1
} ramp;

layout(location = 0) in float t;
layout(location = 0) out vec4 colour;

void main()
{
    const float x = clamp(t, 0.0, 1.0) * 4.0;
    const int i = min(int(x), 3);
    colour = vec4(mix(ramp.stops[i].rgb, ramp.stops[i + 1].rgb, x - float(i)), 1.0);
}
//@@ end
