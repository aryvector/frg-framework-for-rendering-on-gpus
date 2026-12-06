//@@ step 22
#version 450
// A vertex of the chart: placed by the scan; its colour is its band's, taken by the triangles it comes first in.
layout(location = 0) in vec2 position;
layout(location = 0) flat out vec3 colour;

const uint kEdges = 65u;
// The ribbons' colours, from the bottom band to the top: plum, magenta, orange, pale gold (5A2A82, C2357F, F28C28,
// FFE8A3); every second band a little darker, so neighbours part.
const vec3 kStops[4] = vec3[4](vec3(90.0, 42.0, 130.0) / 255.0, vec3(194.0, 53.0, 127.0) / 255.0,
                               vec3(242.0, 140.0, 40.0) / 255.0, vec3(255.0, 232.0, 163.0) / 255.0);

void main()
{
    // gl_VertexIndex is the index the index buffer gave: column * 65 + edge.
    const uint band = min(uint(gl_VertexIndex) % kEdges, 63u);
    const float t = float(band) / 63.0 * 3.0;
    const uint i = min(uint(t), 2u);
    const vec3 c = mix(kStops[i], kStops[i + 1u], t - float(i));
    colour = band % 2u == 0u ? c : c * 0.8;
    gl_Position = vec4(position, 0.0, 1.0);
}
//@@ end
