//@@ step 15
#version 450
//@@ step 15 until 18
// A box's surface: its colour, lit by its face's direction.
//@@ step 18
// A box's surface: its colour, lit by its face's direction. With mode 1, pale blue stripes instead, and nothing
// between them.
//@@ step 15
layout(location = 0) flat in vec3 faceNormal;
layout(location = 1) flat in vec3 colour;
//@@ step 18

layout(push_constant) uniform Draw
{
    mat4 viewProjection;
    uint mode;
} draw;
//@@ step 15

layout(location = 0) out vec4 outColour;

//@@ step 18
const vec3 kStripe = vec3(0.30, 0.70, 0.95);
//@@ step 15
const vec3 kSun = vec3(-0.4, 0.8, 0.45);   // towards the light

void main()
{
//@@ step 18
    if (draw.mode == 1u)
    {
        // Stripes three pixels wide, eight apart, along the diagonal.
        if (mod(gl_FragCoord.x + gl_FragCoord.y, 8.0) >= 3.0)
            discard;
        outColour = vec4(kStripe, 1.0);
        return;
    }
//@@ step 15
    outColour = vec4(colour * (0.55 + 0.45 * max(dot(faceNormal, kSun), 0.0)), 1.0);
}
//@@ end
