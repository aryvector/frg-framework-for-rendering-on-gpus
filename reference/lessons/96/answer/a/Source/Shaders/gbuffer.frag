//@@ step 10
#version 460

// The first pass stores what the texture will need, and samples nothing. Here, drawn forward, every 2 by 2 block of
// pixels is one triangle's, so dFdx and dFdy are the rates of this tile's coordinate: they are stored with it.
layout(location = 0) in vec2 uv;
layout(location = 1) flat in uint place;

layout(location = 0) out vec2 outUv;
layout(location = 1) out vec4 outRates;   // the coordinate's change one pixel right (xy), one pixel down (zw)
layout(location = 2) out uint outPlace;   // the texture's place plus 1: 0, the clear, is the sky

void main()
{
    outUv    = uv;
    outRates = vec4(dFdx(uv), dFdy(uv));
    outPlace = place + 1u;
}
//@@ end
