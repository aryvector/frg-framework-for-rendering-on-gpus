#version 450
layout(location = 0) out vec4 out_color;
void main()
{
    float x = gl_FragCoord.x / 256.0;
    vec3 red = vec3(1.0, 0.235, 0.235);
    vec3 blue = vec3(0.235, 0.235, 1.0);
    vec3 c = blue; switch (int(x * 2.0)) { case 0: c = red; break; default: c = blue; break; }
    out_color = vec4(c, 1.0);
}
