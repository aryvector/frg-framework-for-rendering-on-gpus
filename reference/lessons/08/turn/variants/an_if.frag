#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    int tile = gl_PrimitiveID / 2;              // two triangles to a tile, as two to a face on the cube
    int ring = tile / 12;                       // twelve tiles to a ring, counted from the top
    int sector = tile % 12;                     // which of the twelve, around the ring
    float odd = float((ring + sector) % 2);     // 0 or 1, changing at every step across or down
    vec3 white = vec3(1.0, 1.0, 1.0);           // ring 0, sector 0, and every tile an even number of steps from it
    vec3 red = vec3(0.9, 0.2, 0.2);             // the tiles in between
    if (odd > 0.5) out_color = vec4(red, 1.0); else out_color = vec4(white, 1.0);
}
