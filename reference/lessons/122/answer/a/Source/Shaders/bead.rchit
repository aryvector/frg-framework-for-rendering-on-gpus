//@@ step 11
#version 460
#extension GL_EXT_ray_tracing : require

struct Bead
{
    vec4 centreRadius;
    vec4 colour;
};
layout(set = 0, binding = 2, std430) readonly buffer Beads { Bead beads[]; };

layout(location = 0) rayPayloadInEXT vec3 colour;
hitAttributeEXT vec3 normal;   // what the intersection shader wrote
//@@ step 13

// Blinn-Phong (Lesson 09), with a white light from the upper left, in front.
const vec3  kLightDirection = vec3(-0.4364, 0.6547, 0.6172);   // towards the light: length 1
const float kAmbient        = 0.10;
const float kShininess      = 32.0;
//@@ step 11

void main()
{
    const vec3 material = beads[gl_PrimitiveID].colour.rgb;
//@@ step 11 until 13
    colour = material;   // flat, until the light (Step 13)
//@@ step 13
    const vec3 N = normalize(mat3(gl_ObjectToWorldEXT) * normal);   // into the world: the instance is turned
    const vec3 L = kLightDirection;
    const vec3 V = -normalize(gl_WorldRayDirectionEXT);              // towards the camera
    const vec3 H = normalize(L + V);
    const float diffuse  = max(0.0, dot(N, L));
    const float specular = pow(max(0.0, dot(N, H)), kShininess);
    colour = (kAmbient + diffuse) * material + vec3(specular);
//@@ step 11
}
//@@ end
