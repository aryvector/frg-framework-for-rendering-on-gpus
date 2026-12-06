//@@ step 10
#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

// One body of the chain: instance k is the k-th body, reached by following k addresses from the first.
layout(buffer_reference) buffer Node;
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Node
{
    Node  next;     // the next body; 0 ends the chain
    float orbit;    // distance from the body before, in pixels
    float size;     // radius, in pixels
    float phase;    // radians at time 0
    float speed;    // radians a frame
    uint  colour;   // red in the lowest byte
    uint  unused;
};

layout(push_constant) uniform Push
{
    uint64_t head;   // the first body's node
    vec2     size;   // the target's size
    float    time;   // the frame
    uint     trail;
} push;

layout(location = 0) flat out uvec2 body;   // the body's node, as a number: the fragment shader reads it
layout(location = 1) out float fade;

const uint kMaxNodes = 8u;
const uint kSegments = 48u;
const float kTau = 6.28318530718;

void main()
{
    Node node = Node(push.head);
    vec2 centre = 0.5 * push.size;
    bool found = false;
    for (uint i = 0u; i < kMaxNodes; ++i)
    {
        const float angle = node.phase + node.speed * push.time;
        centre += node.orbit * vec2(cos(angle), sin(angle));
        if (i == uint(gl_InstanceIndex)) { found = true; break; }
        node = node.next;
        if (uint64_t(node) == 0ul) break;
    }
    if (!found) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); body = uvec2(0u); fade = 0.0; return; }

    // The disc: triangle t of kSegments, corner c: the centre, then two points of the rim.
    const uint t = uint(gl_VertexIndex) / 3u;
    const uint c = uint(gl_VertexIndex) % 3u;
    vec2 p = centre;
    if (c != 0u)
    {
        const float a = kTau * float(t + c - 1u) / float(kSegments);
        p += node.size * vec2(cos(a), sin(a));
    }
    gl_Position = vec4(p / push.size * 2.0 - 1.0, 0.0, 1.0);
    body = unpackUint2x32(uint64_t(node));
    fade = 0.0;
}
//@@ end
