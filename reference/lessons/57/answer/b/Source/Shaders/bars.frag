//@@ step 22
#version 450
// A bar's colour: from violet for the darkest bin to amber for the brightest.
layout(location = 0) flat in uint bin;
layout(location = 0) out vec4 colour;

void main()
{
    colour = vec4(mix(vec3(0.42, 0.36, 0.85), vec3(1.0, 0.82, 0.35), float(bin) / 63.0), 1.0);
}
//@@ end
