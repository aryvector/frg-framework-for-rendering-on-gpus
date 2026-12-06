//@@ step 9
#version 450
// Harbour: the sea at night, lit where the ground is inside every plane of the beam, and the lamp.
layout(location = 0) in vec2 vMap;
layout(location = 0) out vec4 colour;

layout(push_constant) uniform Beam
{
    vec4 planes[6];
} beam;

void main()
{
    vec3 ground = vec3(vMap.x, 0.0, vMap.y);
    bool lit = true;
    for (int p = 0; p < 6; ++p)
        if (dot(beam.planes[p].xyz, ground) + beam.planes[p].w < 0.0)
            lit = false;
    vec3 sea = lit ? vec3(0.114, 0.231, 0.361) : vec3(0.039, 0.086, 0.157);   // 1D3B5C, 0A1628
    if (distance(vMap, vec2(0.0, 34.0)) < 0.8)
        sea = vec3(1.0, 0.878, 0.541);                                       // the lamp, FFE08A
    colour = vec4(sea, 1.0);
}
//@@ end
