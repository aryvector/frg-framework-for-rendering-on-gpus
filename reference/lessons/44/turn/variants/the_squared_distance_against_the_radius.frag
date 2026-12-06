#version 450

layout(location = 0) in vec2 v_uv;       // where on the quad: 0 to 1 across, 0 to 1 down

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;   // the camera position, world space, in .xyz
    vec4  u_light;    // the light position, world space, in .xyz
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

const vec4  kFar    = vec4(1.0, 0.0, 0.0, 0.5);   // red, half covering: drawn first
const vec4  kMid    = vec4(0.0, 1.0, 0.0, 0.5);   // green
const vec4  kNear   = vec4(0.0, 0.0, 1.0, 0.5);   // blue: drawn last, nearest the eye
const float kRadius = 0.45;                       // each disc's radius, in a panel's coordinates

// Porter and Duff's over, premultiplied: src in front of dst.
vec4 Over(vec4 src, vec4 dst) { return src + dst * (1.0 - src.a); }
// A colour premultiplied by its coverage.
vec4 Premultiply(vec4 c) { return vec4(c.rgb * c.a, c.a); }

void main()
{
    bool grouped = v_uv.x >= 0.5;                                   // the right panel
    vec2 p = vec2(fract(v_uv.x * 2.0), v_uv.y) * 2.0 - 1.0;         // -1 to 1 across and down a panel
    float inFar  = 1.0 - step(kRadius, dot(p - vec2(-0.3,  0.2), p - vec2(-0.3,  0.2)));   // 1 inside the disc, 0 outside
    float inMid  = 1.0 - step(kRadius, dot(p - vec2( 0.3,  0.2), p - vec2( 0.3,  0.2)));
    float inNear = 1.0 - step(kRadius, dot(p - vec2( 0.0, -0.3), p - vec2( 0.0, -0.3)));
    vec4 far = Premultiply(kFar) * inFar, mid = Premultiply(kMid) * inMid, near = Premultiply(kNear) * inNear;
    vec4 background = vec4(0.0, 0.0, 0.0, 1.0);                     // opaque black
    vec4 inOrder = Over(near, Over(mid, Over(far, background)));    // drawn far to near
    vec4 layer   = Over(near, Over(mid, vec4(0.0)));                // mid and near into a transparent layer first
    vec4 viaLayer = Over(layer, Over(far, background));             // then the layer over the scene
    out_color = vec4((grouped ? viaLayer : inOrder).rgb, 1.0);
}
