#version 450
layout(location=0) out vec4 c;
layout(push_constant) uniform PC { mat4 m; vec4 a; vec4 b; vec2 res; vec2 mo; float t; int f; } pc;
void main(){ float g = gl_FragCoord.x / pc.res.x; c = vec4(smoothstep(0.0,1.0,g),0,0,1); }
