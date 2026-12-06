//@@ step 22
#version 450
// One bar a bin, drawn as one instance of six vertices; the viewport is the chart, so x and y run over the chart.
layout(location = 0) in uint count;      // per instance: the count of bin gl_InstanceIndex
layout(location = 0) flat out uint bin;

void main()
{
    // Two triangles: the bar's bottom left, bottom right, top right; bottom left, top right, top left.
    const vec2 corners[6] = vec2[6](vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0),
                                    vec2(0.0, 0.0), vec2(1.0, 1.0), vec2(0.0, 1.0));
    const vec2 c = corners[gl_VertexIndex];
    const float across = (float(gl_InstanceIndex) + c.x * 6.0 / 7.0) / 64.0;   // 6 of every 7 pixels
    const float up = c.y * min(sqrt(float(count)) / 128.0, 1.0);             // 16384 fills the chart
    gl_Position = vec4(across * 2.0 - 1.0, 1.0 - up * 2.0, 0.0, 1.0);        // y down in Vulkan's clip space
    bin = uint(gl_InstanceIndex);
}
//@@ end
