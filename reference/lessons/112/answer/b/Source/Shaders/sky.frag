//@@ step 14
#version 450
// Telescope: the night, a little lighter inside the telescope's view, with a rim.
layout(location = 0) out vec4 colour;

layout(push_constant) uniform View
{
    vec2  centre;
    float radius;
    uint  plant;
} view;

void main()
{
    float d = distance(gl_FragCoord.xy, view.centre);
    vec3 sky = vec3(0.027, 0.043, 0.102);                     // 070B1A
    if (d < view.radius)
        sky = mix(vec3(0.075, 0.110, 0.208), sky, d / view.radius);   // 131C35 at the middle
    if (abs(d - view.radius) < 1.5)
        sky = vec3(0.231, 0.294, 0.420);                      // the rim, 3B4B6B
    colour = vec4(sky, 1.0);
}
//@@ end
