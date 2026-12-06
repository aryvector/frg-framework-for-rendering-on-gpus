#version 450
layout(location = 0) out vec4 out_color;
void main()
{
    float x = gl_FragCoord.x / 256.0;
    vec3 red = vec3(1.0, 0.235, 0.235);
    vec3 blue = vec3(0.235, 0.235, 1.0);
    vec3 c; if (x < 0.5) c = red; else c = blue;
    out_color = vec4(c, 1.0);
}
