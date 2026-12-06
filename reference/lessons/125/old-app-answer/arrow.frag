//@@ step 10
#version 460
layout(location = 0) in vec3 worldPos;
layout(location = 1) in vec3 objectPos;
layout(location = 0) out vec4 colour;
void main() {
  if (objectPos.x > -0.25) { colour = vec4(0.9, 0.2, 0.2, 1.0); return; }   // the head: in front of x = -0.25
  if (fract(objectPos.x * 10.0) < 0.5) discard;                            // the shaft, cut into stripes
  colour = vec4(0.9, 0.8, 0.2, 1.0);
}
//@@ end
