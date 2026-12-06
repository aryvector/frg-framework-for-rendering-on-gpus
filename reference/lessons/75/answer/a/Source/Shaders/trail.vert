//@@ step 12
#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

// The trails: instance k is body k's, and its vertex j is where body k was j frames ago, its colour fading into the sky.
layout(buffer_reference) buffer Node;
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Node
{
    Node  next;
    float orbit;
    float size;
    float phase;
    float speed;
    uint  colour;
    uint  unused;
};

layout(push_constant) uniform Push
{
    uint64_t head;
    vec2     size;
    float    time;
    uint     trail;
} push;

layout(location = 0) flat out uvec2 body;
layout(location = 1) out float fade;

const uint kMaxNodes = 8u;

void main()
{
    const float ago = float(gl_VertexIndex);
    const float time = push.time - ago;
    Node node = Node(push.head);
    vec2 p = 0.5 * push.size;
    bool found = false;
    for (uint i = 0u; i < kMaxNodes; ++i)
    {
        const float angle = node.phase + node.speed * time;
        p += node.orbit * vec2(cos(angle), sin(angle));
        if (i == uint(gl_InstanceIndex)) { found = true; break; }
        node = node.next;
        if (uint64_t(node) == 0ul) break;
    }
    if (!found) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); body = uvec2(0u); fade = 0.0; return; }
    gl_Position = vec4(p / push.size * 2.0 - 1.0, 0.0, 1.0);
    body = unpackUint2x32(uint64_t(node));
    fade = ago / float(push.trail);
}
//@@ end
