//@@ step 9
#version 450
// The G-buffer's first pass: what the surface is, at every fragment that passes the depth test.
layout(location = 0) out vec4 outAlbedo;   // RGBA8:   4 bytes
layout(location = 1) out vec4 outNormal;   // RGBA16F: 8 bytes
const vec3 kAlbedo[4] = vec3[4](vec3(0.8, 0.8, 0.8), vec3(0.9, 0.3, 0.2), vec3(0.2, 0.7, 0.3), vec3(0.2, 0.4, 0.9));
const vec3 kNormal[4] = vec3[4](vec3(0.0, 0.0, -1.0), vec3(0.5, 0.0, -0.866), vec3(-0.5, 0.3, -0.812), vec3(0.0, -0.6, -0.8));
void main() {
    const uint layer = uint(gl_PrimitiveID) / 2u;   // two triangles a layer, in b2f.bin's order
    outAlbedo = vec4(kAlbedo[layer], 1.0);
    outNormal = vec4(normalize(kNormal[layer]), 1.0);
}
//@@ end
