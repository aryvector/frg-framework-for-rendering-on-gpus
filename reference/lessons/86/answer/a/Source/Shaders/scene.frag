//@@ step 9
#version 450
//@@ step 9 until 13
// A box's surface: its colour, lit by its face's direction, with lit windows on a building's walls.
//@@ step 13
// A box's surface: its colour, lit by its face's direction, with lit windows on a building's walls. With mode 2, red
// stripes instead, and nothing between them.
//@@ step 9
layout(location = 0) in vec3 world;
layout(location = 1) flat in vec3 faceNormal;
layout(location = 2) flat in vec4 colour;
//@@ step 13

layout(push_constant) uniform Draw
{
    mat4 viewProjection;
    uint mode;
} draw;
//@@ step 9

layout(location = 0) out vec4 outColour;

//@@ step 13
const vec3 kStripe = vec3(0.93, 0.18, 0.14);
//@@ step 9
const vec3 kWindow = vec3(1.0, 0.82, 0.42);
const vec3 kSun = vec3(-0.4, 0.8, 0.45);   // towards the light

void main()
{
//@@ step 13
    if (draw.mode == 2u)
    {
        // Stripes three pixels wide, eight apart, along the diagonal.
        if (mod(gl_FragCoord.x + gl_FragCoord.y, 8.0) >= 3.0)
            discard;
        outColour = vec4(kStripe, 1.0);
        return;
    }
//@@ step 9
    vec3 c = colour.rgb * (0.55 + 0.45 * max(dot(faceNormal, kSun), 0.0));
    if (colour.a > 0.5 && abs(faceNormal.y) < 0.5)
    {
        // Windows: a grid of cells 0.8 wide and 1 high on each wall; the middle of a cell is a window, lit or dark.
        const float along = abs(faceNormal.x) > 0.5 ? world.z : world.x;
        const vec2 cell = vec2(along / 0.8, world.y);
        const vec2 inCell = fract(cell);
        if (inCell.x > 0.3 && inCell.x < 0.7 && inCell.y > 0.35 && inCell.y < 0.8)
        {
            const vec2 which = floor(cell);
            const bool lit = fract(sin(dot(which, vec2(12.9898, 78.233))) * 43758.5453) > 0.4;
            c = lit ? kWindow : c * 0.45;
        }
    }
    outColour = vec4(c, 1.0);
}
//@@ end
