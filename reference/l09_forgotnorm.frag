#version 450
layout(location=0) in vec2 v_uv;
layout(location=1) in vec3 v_n;
layout(location=2) in vec3 v_w;
layout(location=0) out vec4 c;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 li; vec2 res; vec2 mo; float t; int f; } pc;
void main(){
 vec3 N=v_n;                                  // the bug: interpolated normal used as is
 vec3 L=normalize(pc.li.xyz-v_w); vec3 V=normalize(pc.cam.xyz-v_w); vec3 H=normalize(L+V);
 float diff=max(0.0,dot(N,L)); float spec=pow(max(0.0,dot(N,H)),32.0);
 c=vec4(vec3(0.8,0.3,0.3)*(0.1+diff)+spec,1.0);
}
