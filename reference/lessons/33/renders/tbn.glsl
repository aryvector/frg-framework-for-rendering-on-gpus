    vec3 N = normalize(v_normal);
    vec3 dpdx = dFdx(v_world), dpdy = dFdy(v_world);
    vec2 duvdx = dFdx(v_uv), duvdy = dFdy(v_uv);
    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x;              // how uv turns against the screen
    vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;            // the world's change per unit of u
    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;            // and per unit of v
    vec3 T = normalize(dpdu - N * dot(N, dpdu));                    // Gram-Schmidt: along the surface, across N
    float handedness = dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0;
    vec3 B = cross(N, T) * handedness;
    vec3 tn = texture(u_tex, v_uv).xyz * 2.0 - 1.0;
    vec3 n = normalize(mat3(T, B, N) * tn);
