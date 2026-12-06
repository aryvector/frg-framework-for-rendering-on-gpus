// The lesson's light: Lambert from the light's position, in the plane's orange, with a little ambient.
vec4 Light(vec3 n)
{
    vec3 L = normalize(pc.u_light.xyz - v_world);
    float diffuse = max(dot(n, L), 0.0);
    return vec4(vec3(0.9, 0.5, 0.3) * (0.08 + diffuse), 1.0);
}
