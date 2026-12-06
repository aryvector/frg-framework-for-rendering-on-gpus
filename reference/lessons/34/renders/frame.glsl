    vec3 N = normalize(v_normal);
    vec3 dpdx = dFdx(v_world), dpdy = dFdy(v_world);   // how the point moves to the next pixel across, and down
    vec2 duvdx = dFdx(v_uv), duvdy = dFdy(v_uv);       // and how the coordinate moves
    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x; // how uv turns against the screen
    vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;   // the world's change per unit of u
    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;   // and per unit of v
    vec3 T = normalize(dpdu - N * dot(N, dpdu));       // along the surface, square to N
    float handedness = dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0;   // does cross(N, T) point the way v grows?
    vec3 B = cross(N, T) * handedness;                 // it does now
