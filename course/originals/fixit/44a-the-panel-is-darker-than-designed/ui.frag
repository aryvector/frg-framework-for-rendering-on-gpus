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

const vec4 kSky    = vec4(0.2, 0.4, 0.8, 1.0);   // the scene: an opaque sky
const vec4 kPanel  = vec4(1.0, 1.0, 1.0, 0.6);   // the menu's panel: white, see-through
const vec4 kButton = vec4(1.0, 0.5, 0.0, 1.0);   // a button on the panel: orange, opaque

// Porter and Duff's over, premultiplied: src in front of dst.
vec4 Over(vec4 src, vec4 dst) { return src + dst * (1.0 - src.a); }
vec4 Premultiply(vec4 c) { return vec4(c.rgb * c.a, c.a); }
// 1 inside the rectangle from lo to hi, 0 outside.
float Inside(vec2 p, vec2 lo, vec2 hi) { return step(lo.x, p.x) * step(lo.y, p.y) * step(p.x, hi.x) * step(p.y, hi.y); }

void main()
{
    // The menu is drawn into a transparent layer of its own, the panel and then the button on it.
    vec4 panel  = Premultiply(kPanel)  * Inside(v_uv, vec2(0.10, 0.20), vec2(0.90, 0.80));
    vec4 button = Premultiply(kButton) * Inside(v_uv, vec2(0.35, 0.40), vec2(0.65, 0.60));
    vec4 ui = Over(button, Over(panel, vec4(0.0)));

    // Then the layer goes over the scene: "the usual alpha blend, the UI's colour by its alpha".
    vec3 scene = kSky.rgb;
    out_color = vec4(mix(scene, ui.rgb, ui.a), 1.0);
}
