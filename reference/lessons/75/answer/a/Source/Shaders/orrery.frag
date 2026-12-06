//@@ step 10
#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

// A body, or a point of the trail: its colour read from the body's node, by the address the vertex shader found.
layout(buffer_reference) buffer Node;
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Node
{
    Node  next;
    float orbit;
    float size;
    float phase;
    float speed;
    uint  colour;   // red in the lowest byte
    uint  unused;
};

layout(location = 0) flat in uvec2 body;
layout(location = 1) in float fade;
layout(location = 0) out vec4 target;

const vec3 kSky = vec3(10.0, 14.0, 31.0) / 255.0;

void main()
{
    Node node = Node(packUint2x32(body));
    target = vec4(mix(unpackUnorm4x8(node.colour).rgb, kSky, fade), 1.0);
}
//@@ end
