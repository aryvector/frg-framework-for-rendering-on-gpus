#version 450
layout(location = 0) out vec4 o;
const vec3 kBack = vec3(0.1, 0.2, 0.8);
const vec3 kLeaf = vec3(0.2, 0.8, 0.2);
// Opaque inside 12 pixels of the centre, fading to nothing at 20.
float Alpha() { return clamp((20.0 - distance(gl_FragCoord.xy, vec2(32.0))) / 8.0, 0.0, 1.0); }
void main() {
  // Every path writes the mask: an output left unwritten is undefined, and here
  // it dropped the plane behind entirely.
  if (gl_PrimitiveID < 2) { gl_SampleMask[0] = gl_SampleMaskIn[0]; o = vec4(kBack, 1.0); return; }
  // alpha to coverage: keep n of the 4 samples, n = alpha x 4, rounded
  uint n = uint(round(Alpha() * 4.0));
  gl_SampleMask[0] = int((1u << n) - 1u) & gl_SampleMaskIn[0];   // ANDed with the covered samples
  o = vec4(kLeaf, 1.0);
}
