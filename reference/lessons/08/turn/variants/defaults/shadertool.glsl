// shadertool.glsl — the uniform block every shadertool shader can use.
// Copy this block into your own shaders (or #include it if you compile with -I).
//
// layout(push_constant) uniform PC {
//     mat4  u_mvp;         // model-view-projection (mesh mode; identity in quad mode)
//     vec4  u_camera;      // xyz = camera world position
//     vec4  u_light;       // xyz = light world position
//     vec2  u_resolution;  // framebuffer size, pixels
//     vec2  u_mouse;       // cursor position, pixels, origin top-left
//     float u_time;        // seconds since start
//     int   u_frame;       // frame counter
// } pc;
