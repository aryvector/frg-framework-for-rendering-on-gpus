//@@ step 10
#version 450
layout(set = 0, binding = 0) uniform usampler2D visBuffer;
layout(std430, set = 0, binding = 1) readonly buffer Positions { vec4 positions[]; };
layout(std430, set = 0, binding = 2) readonly buffer Indices   { uint indices[]; };
layout(location = 0) out vec4 o;

vec4 Project(vec3 p) {                 // the same as vis.vert
    vec3 v = p - vec3(0.0, 0.6, 0.0);
    return vec4(v.x, -v.y, 0.5 * v.z, v.z);
}
vec2 FloorUV(vec3 p) { return vec2(p.x * 0.5 + 0.5, (p.z - 1.0) / 4.0); }
vec3 Checker(vec2 uv) {
    float c = mod(floor(uv.x * 8.0) + floor(uv.y * 8.0), 2.0);
    return mix(vec3(0.9, 0.85, 0.7), vec3(0.2, 0.3, 0.55), c);
}

void main() {
    const uint id = texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r;
    if (id == 0u) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }   // no triangle here
    const uint tri = id - 1u;
    const vec2 res = vec2(textureSize(visBuffer, 0));
    vec3 p[3]; vec4 c[3]; vec2 s[3];
    for (int k = 0; k < 3; ++k) {
        p[k] = positions[indices[3u * tri + uint(k)]].xyz;
        c[k] = Project(p[k]);
        s[k] = (c[k].xy / c[k].w * 0.5 + 0.5) * res;          // where the vertex landed, in pixels
    }
    const vec2 e1 = s[1] - s[0], e2 = s[2] - s[0], d = gl_FragCoord.xy - s[0];
    const float den = e1.x * e2.y - e2.x * e1.y;
    const float b1 = (d.x * e2.y - e2.x * d.y) / den, b2 = (e1.x * d.y - d.x * e1.y) / den;
    vec3 w = vec3(1.0 - b1 - b2, b1, b2);                       // the pixel's weights on the screen
    w /= vec3(c[0].w, c[1].w, c[2].w);                          // corrected for perspective
    w /= w.x + w.y + w.z;
    o = vec4(Checker(FloorUV(w.x * p[0] + w.y * p[1] + w.z * p[2])), 1.0);
    // What only the ids know: where the pixel to the right shows another triangle (not the sky), an edge, in white.
    const ivec2 right = ivec2(gl_FragCoord.xy) + ivec2(1, 0);
    if (right.x < textureSize(visBuffer, 0).x) {             // inside the target: a fetch outside it is undefined
        const uint next = texelFetch(visBuffer, right, 0).r;
        if (next != 0u && next != id) o = vec4(1.0);
    }
}
//@@ end
