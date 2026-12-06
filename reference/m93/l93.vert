#version 450
layout(set = 0, binding = 0) readonly buffer Instances { uint instances[]; };
const vec2 kPool[15] = vec2[15](
    vec2(-1, -1), vec2( 1, -1), vec2( 0,  1),
    vec2(-1, -1), vec2( 1, -1), vec2( 1,  1),   vec2(-1, -1), vec2( 1,  1), vec2(-1,  1),
    vec2( 0, -1), vec2( 1,  0), vec2( 0,  1),   vec2( 0, -1), vec2( 0,  1), vec2(-1,  0));
layout(location = 0) flat out uint vMesh;
vec2 ObjectCentre(uint i) { return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u)); }
void main() {
    uint object = instances[gl_InstanceIndex];
    gl_Position = vec4(ObjectCentre(object) + 0.08 * kPool[gl_VertexIndex], 0.0, 1.0);
    vMesh = object % 3u;
}
