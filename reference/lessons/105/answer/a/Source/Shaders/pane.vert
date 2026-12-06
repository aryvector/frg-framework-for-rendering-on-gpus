//@@ step 9
#version 450

layout(push_constant) uniform PaneBlock
{
    vec2  centre;   // clip space
    vec2  radius;   // clip space, x and y
    vec4  colour;   // rgb, and alpha
    float depth;
    uint  first;
} pane;

const int kSegments = 64;   // triangles round the centre

// Vertex i of a disc: triangle i / 3, whose corner 0 is the centre and corners 1 and 2 are on the rim.
void main()
{
    const int triangle = gl_VertexIndex / 3;
    const int corner   = gl_VertexIndex % 3;
    vec2 position = pane.centre;
    if (corner != 0)
    {
        const float angle = 6.28318530718 * float(triangle + corner - 1) / float(kSegments);
        position += pane.radius * vec2(cos(angle), sin(angle));
    }
    gl_Position = vec4(position, pane.depth, 1.0);
}
//@@ end
