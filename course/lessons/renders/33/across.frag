#version 450
// Lesson 33: what one pixel across the screen changes on the plane. Red: |dFdx(v_uv).y|, the change of v, times 100;
// green: |z of dFdx(v_world)| times 25; blue: |dFdx(v_uv).x|, the change of u, times 50 (so the plane is never black).
layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec3 v_world;
layout(location = 0) out vec4 out_color;
void main()
{
    vec2 duv = dFdx(v_uv);
    vec3 dp = dFdx(v_world);
    out_color = vec4(abs(duv.y) * 100.0, abs(dp.z) * 25.0, abs(duv.x) * 50.0, 1.0);
}
