//@@ step 10
#version 450
#extension GL_ARB_sparse_texture2 : require
// The whole map. Every pixel asks whether its texels have memory: where they do, the map; where they do not, a chart:
// amber where the camera wants the tile and it is still waiting for its upload, dark blue elsewhere, with the tile grid.
// Over it, the camera's track so far and the circle of tiles it wants.
layout(set = 0, binding = 0) uniform sampler2D map;
layout(push_constant) uniform View
{
    vec2  camera;   // map coordinates, 0 to 1
    float radius;   // map coordinates
    float tiles;    // tiles across the map
    float frame;    // this frame's number
} view;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 colour;

const vec3 kChart   = vec3(0.090, 0.110, 0.165);   // no memory, not wanted
const vec3 kWaiting = vec3(0.420, 0.300, 0.090);   // no memory, wanted: its upload has not come yet
const vec3 kGrid    = vec3(0.180, 0.215, 0.300);   // the chart's grid, on every tile's edge
const vec3 kTrack   = vec3(0.950, 0.950, 0.900);   // where the camera has been
const vec3 kRing    = vec3(1.000, 0.820, 0.300);   // the circle the camera wants

// The camera's path, in map coordinates: the app's CameraAt, over the map's 2048 texels.
vec2 CameraAt(float frame)
{
    return vec2(1024.0 + 760.0 * sin(0.12 * frame), 250.0 + 10.0 * frame) / 2048.0;
}

float DistanceToSegment(vec2 p, vec2 a, vec2 b)
{
    const vec2 ab = b - a;
    const float t = clamp(dot(p - a, ab) / max(dot(ab, ab), 1e-12), 0.0, 1.0);
    return distance(p, a + t * ab);
}

void main()
{
    const float pixel = fwidth(uv.x);   // one pixel, in map coordinates
    vec4 texel;
    const int code = sparseTextureLodARB(map, uv, 0.0, texel);
    vec3 c;
    if (sparseTexelsResidentARB(code))
        c = texel.rgb;
    else
    {
        // Does the camera want this pixel's tile? The point of the tile nearest the camera is inside its circle.
        const vec2 tile    = floor(uv * view.tiles);
        const vec2 nearest = clamp(view.camera, tile / view.tiles, (tile + 1.0) / view.tiles);
        c = distance(nearest, view.camera) <= view.radius ? kWaiting : kChart;
        const vec2 inTile = fract(uv * view.tiles);
        if (any(lessThan(inTile, vec2(pixel * view.tiles))))
            c = mix(c, kGrid, 0.8);
    }
    // The track: every frame's segment so far, dotted.
    float track = 1e9;
    for (float f = 0.0; f < view.frame; f += 1.0)
        track = min(track, DistanceToSegment(uv, CameraAt(f), CameraAt(f + 1.0)));
    c = mix(c, kTrack, 0.6 * clamp(1.0 - track / pixel, 0.0, 1.0));
    const float ring = abs(distance(uv, view.camera) - view.radius) / pixel;
    c = mix(c, kRing, clamp(1.5 - ring, 0.0, 1.0));
    colour = vec4(c, 1.0);
}
//@@ end
