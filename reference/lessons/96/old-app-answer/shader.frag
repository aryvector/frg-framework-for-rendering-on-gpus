//@@ step 9
#version 450
layout(set = 0, binding = 0) uniform usampler2D visBuffer;
layout(std430, set = 0, binding = 1) readonly buffer Positions { vec4 positions[]; };
layout(std430, set = 0, binding = 2) readonly buffer Indices   { uint indices[]; };
layout(set = 0, binding = 3) uniform sampler2D tex;
layout(location = 0) out vec4 o;
vec4 Project(vec3 p) {                 // camera 1.2 above the floor, looking down at it
  vec3 v = p - vec3(0.0, 1.2, 0.0);
  const float s = 0.4327, c = 0.9015;  // sin and cos of the pitch, about 25.6 degrees
  float y = c * v.y + s * v.z, z = -s * v.y + c * v.z;
  return vec4(v.x, -y, 0.5 * z, z);
}
vec2 CornerUV(uint vertexIndex) { uint c = vertexIndex % 4u; return vec2(float(c & 1u), float(c >> 1u)); }
// The triangle's texture coordinate at any screen position: the same
// reconstruction as Lesson 95, perspective-correct.
vec2 UVAt(vec2 px, vec2 s[3], vec4 c[3], vec2 uv[3]) {
  vec2 e1 = s[1] - s[0], e2 = s[2] - s[0], d = px - s[0];
  float den = e1.x * e2.y - e2.x * e1.y;
  float b1 = (d.x * e2.y - e2.x * d.y) / den;
  float b2 = (e1.x * d.y - d.x * e1.y) / den;
  vec3 q = vec3(1.0 - b1 - b2, b1, b2) / vec3(c[0].w, c[1].w, c[2].w);
  q /= (q.x + q.y + q.z);
  return q.x * uv[0] + q.y * uv[1] + q.z * uv[2];
}
void main() {
  uint id = texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r;
  if (id == 0u) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }
  uint tri = id - 1u;
  vec2 res = vec2(textureSize(visBuffer, 0));
  vec2 s[3]; vec4 c[3]; vec2 uv[3];
  for (int k = 0; k < 3; ++k) {
    uint vi = indices[3u * tri + uint(k)];
    c[k] = Project(positions[vi].xyz);
    s[k] = (c[k].xy / c[k].w * 0.5 + 0.5) * res;
    uv[k] = CornerUV(vi);
  }
  vec2 here = UVAt(gl_FragCoord.xy, s, c, uv);
  // The rate of change the sampler needs, from THIS triangle: its coordinate
  // one pixel to the right and one pixel down, whatever those pixels hold.
  vec2 ddx = UVAt(gl_FragCoord.xy + vec2(1.0, 0.0), s, c, uv) - here;
  vec2 ddy = UVAt(gl_FragCoord.xy + vec2(0.0, 1.0), s, c, uv) - here;
  o = textureGrad(tex, here, ddx, ddy);
  // What only the ids know, as in Lesson 95: where the pixel to the right shows another triangle (not the sky), white.
  const ivec2 right = ivec2(gl_FragCoord.xy) + ivec2(1, 0);
  if (right.x < textureSize(visBuffer, 0).x) {           // inside the target: a fetch outside it is undefined
    const uint next = texelFetch(visBuffer, right, 0).r;
    if (next != 0u && next != id) o = vec4(1.0);
  }
}
//@@ end
