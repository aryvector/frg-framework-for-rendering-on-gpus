//@@ step 9
#version 450
// Harbour: one triangle over the whole map.
layout(location = 0) out vec2 vMap;   // the map's x and z, in world units

void main()
{
    vec2 corner = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2));
    gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
    vMap = (corner * 2.0 - 1.0) * 40.0;
}
//@@ end
