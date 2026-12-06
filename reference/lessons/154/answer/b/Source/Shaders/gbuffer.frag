//@@ step 16
#version 460

// The G-buffer's fragment shader: what this pixel sees, in three images. The albedo; the point in the world, with
// the surface's number in w (the clear leaves -1 where nothing is drawn: the sky); the normal.
layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) flat in uint vSurface;

layout(location = 0) out vec4 albedo;
layout(location = 1) out vec4 position;
layout(location = 2) out vec4 normal;

// The surfaces' albedos: the floor, the red wall, the white wall, the tall box, the blue box.
const vec3 kAlbedo[5] = vec3[5](vec3(0.58, 0.56, 0.52), vec3(0.80, 0.12, 0.10), vec3(0.80, 0.80, 0.78),
                                vec3(0.80, 0.80, 0.78), vec3(0.15, 0.28, 0.80));

void main()
{
    albedo   = vec4(kAlbedo[vSurface], 1.0);
    position = vec4(vPosition, float(vSurface));
    normal   = vec4(normalize(vNormal), 0.0);
}
//@@ end
