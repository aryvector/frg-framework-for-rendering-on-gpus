//@@ step 11
#version 450
// Inspector: the shape from the command (the vertex's place in the pool), the object from the instance list.
struct Object { vec2 centre; float radius; uint mesh; };
layout(std430, set = 0, binding = 0) readonly buffer Objects { Object objects[]; };
layout(std430, set = 0, binding = 1) readonly buffer Draws {
    uint commandCount; uint listSize; uint objectCount; uint pad;
    uvec4 cmd[8];
    uint instances[];
};
layout(push_constant) uniform Spin { float turn; } spin;

layout(location = 0) in vec2 inPosition;   // on the unit circle
layout(location = 1) in vec3 inColour;
layout(location = 0) out vec3 vColour;

void main()
{
    const uint object = instances[gl_InstanceIndex];
    const Object o = objects[object];
    const float a = (object & 1u) == 0u ? spin.turn : -spin.turn;
    const vec2 turned = vec2(cos(a) * inPosition.x - sin(a) * inPosition.y, sin(a) * inPosition.x + cos(a) * inPosition.y);
    const vec2 field = o.centre + o.radius * turned;          // in the field's pixels, 384 x 384
    gl_Position = vec4(field / 192.0 - 1.0, 0.0, 1.0);
    vColour = inColour;
}
//@@ end
