#version 450
// One vertex of a tree or of the land: the mesh's vertex, scaled to its tree and moved to its foot. Which tree:
// gl_InstanceIndex. Which row of the table of materials: by what the vertex is, from the slots the app pushes.
layout(location = 0) in vec3 position;   // the tree's mesh: foot at the origin, 1 high
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;         // x: what it is, 0 bark, 1 crown, 2 ground, 3 rock, 4 snow; y: 0 to 1 up it

struct Tree
{
    vec3  foot;
    float height;
    float spread;
    uint  species;
    uint  unused0;
    uint  unused1;
};

layout(std430, set = 0, binding = 0) readonly buffer Trees
{
    Tree trees[];
};

layout(push_constant) uniform Draw
{
    mat4  viewProjection;
    uint  slots[8];   // bark, pine, birch, maple, ground, rock, snow, culled
    float dot;
    uint  grey;
    uint  wedge;
} draw;

layout(location = 0) out vec3 world;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out float along;
layout(location = 3) flat out uint slot;

void main()
{
    Tree tree = trees[gl_InstanceIndex];
    float across = draw.dot > 0.0 ? draw.dot / 0.3 : tree.height * tree.spread;
    vec3 size = vec3(across, tree.height, across);
    world = tree.foot + position * size;
    worldNormal = normal / size;
    along = draw.dot > 0.0 ? 1.0 : uv.y;
    uint what = uint(uv.x);
    uint use = what == 0u ? 0u : (what == 1u ? 1u + tree.species : what + 2u);
    if (draw.grey == 1u && what <= 1u)
        use = 7u;
    slot = draw.slots[use];
    gl_Position = draw.viewProjection * vec4(world, 1.0);
}
