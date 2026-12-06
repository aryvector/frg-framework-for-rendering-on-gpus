#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    float tile = float(gl_PrimitiveID) / 2.0;              // two triangles to a tile, as two to a face on the cube
    float ring = floor(tile / 12.0);                       // twelve tiles to a ring, counted from the top
    float sector = mod(tile, 12.0);                     // which of the twelve, around the ring
    float odd = mod(ring + sector, 2.0);     // 0 or 1, changing at every step across or down
    vec3 white = vec3(1.0, 1.0, 1.0);           // ring 0, sector 0, and every tile an even number of steps from it
    vec3 red = vec3(0.9, 0.2, 0.2);             // the tiles in between
    out_color = vec4(mix(white, red, odd), 1.0);
}
