#version 450

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;      // 0 to 1 across the picture
    vec3 sum = vec3(0.0);
    // Light (x, y) of the grid sits at ((x, y) + 0.5) / 8: in grid units, uv * 8 - 0.5 puts every centre on whole
    // numbers. Only the four centres round the pixel are close enough to add anything; each other adds under 0.000004.
    vec2 grid = uv * 8.0 - 0.5;
    ivec2 corner = ivec2(floor(grid));                // the centre with the smaller x and y: left of the pixel, and above
    for (int k = 0; k < 4; ++k)
    {
        ivec2 c = corner + ivec2(k % 2, k / 2);
        if (c.x < 0 || c.y < 0 || c.x > 7 || c.y > 7)
            continue;                                 // no light there: the grid is 8 by 8
        int i = c.y * 8 + c.x;
        vec2 centre = (vec2(corner) + 0.5) / 8.0;
        vec2 d = uv - centre;
        vec3 colour = 0.5 + 0.5 * cos(6.2831853 * (float(i) / 64.0 + vec3(0.0, 0.33, 0.67)));
        sum += colour * exp(-dot(d, d) * 800.0);
    }
    out_color = vec4(sum, 1.0);
}
