//@@ step 10
#version 450
// An ember: a disc of alpha 0.55 that fades out over its outer quarter, written premultiplied: its colour already
// times its alpha, so that the blend puts it over what is there with ONE and ONE_MINUS_SRC_ALPHA.
layout(location = 0) in vec2 local;
layout(location = 1) flat in vec3 colour;

layout(location = 0) out vec4 result;

const float kAlpha = 0.55;

void main()
{
    const float r = length(local);
    if (r > 1.0)
        discard;
    const float alpha = kAlpha * (1.0 - smoothstep(0.75, 1.0, r));
    result = vec4(colour * alpha, alpha);
}
//@@ end
