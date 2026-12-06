//@@ step 13
#version 450
// One house: its mesh's vertex, in plot units, moved to the plot its instance stands for.
layout(location = 0) in vec2 corner;
layout(location = 1) in vec3 colour;

layout(std430, set = 0, binding = 1) readonly buffer Plots
{
    uint plots[];
};

layout(location = 0) flat out vec3 shade;

void main()
{
    uint plot = plots[gl_InstanceIndex];                     // gl_InstanceIndex counts from the command's firstInstance
    vec2 pixel = 16.0 + (vec2(plot % 12u, plot / 12u) + corner) * 32.0;   // a 512 x 512 layout, y down
    gl_Position = vec4(pixel / 256.0 - 1.0, 0.0, 1.0);
    shade = colour;
}
//@@ end
