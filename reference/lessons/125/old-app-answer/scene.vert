//@@ step 10
#version 460
layout(location = 0) in vec3 inPos;
layout(push_constant) uniform PC { mat4 viewProj; mat4 model; } pc;   // 128 bytes: the guaranteed minimum
layout(location = 0) out vec3 worldPos;
layout(location = 1) out vec3 objectPos;
void main() {
  vec4 w = pc.model * vec4(inPos, 1.0);
  worldPos = w.xyz; objectPos = inPos;
  gl_Position = pc.viewProj * w;
}
//@@ end
