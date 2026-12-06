#version 450
// The first pass, at half resolution: each texel writes its own coordinates,
// so the second pass can be checked texel by texel.
layout(location = 0) out vec4 o;
void main() {
  vec2 texel = floor(gl_FragCoord.xy);
  o = vec4(texel / 63.0, 0.5, 1.0);
}
