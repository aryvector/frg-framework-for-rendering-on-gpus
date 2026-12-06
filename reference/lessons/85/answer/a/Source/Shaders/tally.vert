//@@ step 14
#version 450
// The tally, along the bottom 32 rows: instance 0 is the strip, instance 1 a bar one pixel long for each rock kept.
layout(std430, set = 0, binding = 3) readonly buffer Count
{
    uint drawCount;
};

layout(location = 0) flat out vec3 colour;

const vec2 kCorners[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));

void main()
{
    vec2 from = gl_InstanceIndex == 0 ? vec2(0.0, 480.0) : vec2(0.0, 488.0);
    vec2 size = gl_InstanceIndex == 0 ? vec2(512.0, 32.0) : vec2(float(drawCount), 16.0);
    vec2 pixel = from + kCorners[gl_VertexIndex] * size;
    gl_Position = vec4(pixel / 256.0 - 1.0, 0.0, 1.0);
    colour = gl_InstanceIndex == 0 ? vec3(32, 36, 44) / 255.0 : vec3(255, 176, 0) / 255.0;
}
//@@ end
