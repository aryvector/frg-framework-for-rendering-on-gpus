#version 450
layout(location=0) in vec2 v_uv;
layout(location=1) in vec3 v_n;
layout(location=2) in vec3 v_w;
layout(location=0) out vec4 c;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 li; vec2 res; vec2 mo; float t; int f; } pc;
void main(){
 float diff=max(0.0,dot(v_n,vec3(0.0,1.0,0.0)));
 c=vec4(vec3(0.8,0.3,0.3)*diff,1.0);
}
