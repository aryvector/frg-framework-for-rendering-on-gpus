#version 450
layout(set = 0, binding = 0) uniform sampler2D halfRes;
layout(location = 0) out vec4 o;
void main() {
  o = texelFetch(halfRes, ivec2(gl_FragCoord.xy) / 2, 0);
}
