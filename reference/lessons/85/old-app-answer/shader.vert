//@@ step 10
#version 450
// Lesson 85: object gl_InstanceIndex, the command's firstInstance, as a small triangle at its centre, coloured by its
// place in the grid.
vec2 ObjectCentre(uint i) {   // shared with the culling shader: keep them identical
    return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u));
}

layout(location = 0) flat out vec3 vColour;

void main()
{
    const uint id = uint(gl_InstanceIndex);
    // The colour from the object's number, apart from ObjectCentre: red its column, green its row, in eighths.
    vColour = vec3(float((id % 8u) * 32u + 16u), float((id / 8u) * 32u + 16u), 255.0) / 255.0;
    const vec2 corners[3] = vec2[3](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(0.0, 1.0));
    gl_Position = vec4(ObjectCentre(id) + 0.08 * corners[gl_VertexIndex], 0.0, 1.0);
}
