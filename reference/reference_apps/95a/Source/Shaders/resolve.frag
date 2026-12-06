#version 460
#extension GL_EXT_nonuniform_qualifier : require

// The second pass: from a pixel's id to its colour. The triangle's corners are fetched, put on the screen as the
// first pass put them, and the pixel's place among them gives its texture coordinate and its normal.
struct Vertex { float px, py, pz, nx, ny, nz, u, v; };
struct Object { mat4 model; uint material; float uvScale; uint pad0; uint pad1; };

layout(set = 0, binding = 0) uniform usampler2D ids;
layout(std430, set = 1, binding = 0) readonly buffer Vertices { Vertex vertices[]; };
layout(std430, set = 1, binding = 1) readonly buffer Indices  { uint indices[]; };
layout(std430, set = 1, binding = 2) readonly buffer Objects  { Object objects[]; };
layout(set = 2, binding = 0) uniform sampler2D materials[];

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;

layout(location = 0) out vec4 colour;

const vec3 kNight = vec3(0.055, 0.065, 0.110);            // where no object is
const vec3 kLight = normalize(vec3(-0.45, 0.80, 0.40));   // towards the light
const vec3 kHalf  = normalize(kLight + normalize(vec3(0.0, 0.59, 0.81)));   // halfway between the light and the viewer

const uint kNoObject = 0xffffffffu;

// The object an id belongs to: its upper 24 bits, once the 1 is taken off. 0 is no object.
uint ObjectOf(uint id)
{
    return id == 0u ? kNoObject : (id - 1u) >> 8;
}

float Cross2(vec2 a, vec2 b)
{
    return a.x * b.y - b.x * a.y;
}

vec3 Shade(vec3 albedo, vec3 n)
{
    const float diffuse = max(dot(n, kLight), 0.0);
    const float glint   = pow(max(dot(n, kHalf), 0.0), 60.0);
    return albedo * (0.22 + 0.78 * diffuse) + vec3(0.55) * glint;
}

void main()
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const ivec2 size  = textureSize(ids, 0);
    const uint  id    = texelFetch(ids, pixel, 0).r;

    vec3 shaded = kNight;
    if (id != 0u)
    {
        const uint   packed   = id - 1u;
        const uint   triangle = packed & 255u;
        const Object object   = objects[packed >> 8];
        const mat4   toClip   = camera.viewProjection * object.model;

        // The three corners: as the scene's buffers hold them, and where the first pass put them on the screen.
        Vertex corner[3];
        vec4   clip[3];
        vec2   screen[3];
        for (int k = 0; k < 3; ++k)
        {
            corner[k] = vertices[indices[3u * triangle + uint(k)]];
            clip[k]   = toClip * vec4(corner[k].px, corner[k].py, corner[k].pz, 1.0);
            screen[k] = (clip[k].xy / clip[k].w * 0.5 + 0.5) * vec2(size);
        }

        // The pixel's weights among the corners on the screen, then corrected for perspective.
        const vec2  e1  = screen[1] - screen[0];
        const vec2  e2  = screen[2] - screen[0];
        const vec2  d   = gl_FragCoord.xy - screen[0];
        const float den = Cross2(e1, e2);
        const float b1  = Cross2(d, e2) / den;
        const float b2  = Cross2(e1, d) / den;
        vec3 w = vec3(1.0 - b1 - b2, b1, b2) / vec3(clip[0].w, clip[1].w, clip[2].w);
        w /= w.x + w.y + w.z;

        const vec2 uv = w.x * vec2(corner[0].u, corner[0].v) + w.y * vec2(corner[1].u, corner[1].v) +
                        w.z * vec2(corner[2].u, corner[2].v);
        const vec3 n  = w.x * vec3(corner[0].nx, corner[0].ny, corner[0].nz) +
                        w.y * vec3(corner[1].nx, corner[1].ny, corner[1].nz) +
                        w.z * vec3(corner[2].nx, corner[2].ny, corner[2].nz);

        // The object's material: its place in the table of every texture. Level 0, asked for: a full-screen pass has
        // no neighbouring fragments of the same triangle to work a level out from.
        const vec3 albedo = textureLod(materials[nonuniformEXT(object.material)], uv * object.uvScale, 0.0).rgb;
        shaded = Shade(albedo, normalize(mat3(object.model) * n));
    }

    // What only the ids know: where one object ends and the next begins. Two pixels away, each way.
    const ivec2 kAround[4] = ivec2[4](ivec2(2, 0), ivec2(-2, 0), ivec2(0, 2), ivec2(0, -2));
    const uint  mine = ObjectOf(id);
    bool        edge = false;
    for (int k = 0; k < 4; ++k)
    {
        const ivec2 there = clamp(pixel + kAround[k], ivec2(0), size - 1);
        edge = edge || ObjectOf(texelFetch(ids, there, 0).r) != mine;
    }
    colour = vec4(edge ? shaded * 0.25 : shaded, 1.0);
}
