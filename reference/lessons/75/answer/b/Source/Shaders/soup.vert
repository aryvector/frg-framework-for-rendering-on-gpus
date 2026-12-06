//@@ step 17
#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

// Vertex v draws particle (v % 64) x 64 + 63 - v / 64: every strand's tail first, the heads last, so no body covers a
// head. Its position and its colour come from one buffer, through two addresses.
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Positions { vec2 p[]; };
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Colours { vec4 c[]; };

layout(push_constant) uniform Draw
{
    uint64_t positions;
    uint64_t colours;
    vec2     size;   // the target's
} draw;

layout(location = 0) out vec3 colour;

const uint kStrands = 64u;
const uint kLength = 64u;

void main()
{
    const uint v = uint(gl_VertexIndex);
    const uint j = kLength - 1u - v / kStrands;
    const uint i = (v % kStrands) * kLength + j;
    Positions positions = Positions(draw.positions);
    Colours colours = Colours(draw.colours);
    gl_Position = vec4(positions.p[i] / draw.size * 2.0 - 1.0, 0.0, 1.0);
    gl_PointSize = j == 0u ? 9.0 : 4.0;
    colour = colours.c[i].rgb;
}
//@@ end
