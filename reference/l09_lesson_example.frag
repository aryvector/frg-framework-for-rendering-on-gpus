#version 450

layout(location = 0) in vec3 v_normal_world;   // interpolated from vertex shader
layout(location = 1) in vec3 v_pos_world;      // interpolated world position

layout(push_constant) uniform PC {
    vec3 light_pos;
    vec3 camera_pos;
} pc;

layout(location = 0) out vec4 out_color;

void main() {
    vec3 N = normalize(v_normal_world);              // re-normalize after interpolation!
    vec3 L = normalize(pc.light_pos - v_pos_world);   // world-space light direction
    vec3 V = normalize(pc.camera_pos - v_pos_world);  // world-space view direction
    vec3 H = normalize(L + V);                        // halfway vector

    vec3 material = vec3(0.8, 0.3, 0.3);              // red-ish
    vec3 light    = vec3(1.0, 1.0, 1.0);              // white light

    float ambient  = 0.1;
    float diffuse  = max(0.0, dot(N, L));
    float specular = pow(max(0.0, dot(N, H)), 32.0);

    vec3 color = (ambient + diffuse) * material * light + specular * light;
    out_color  = vec4(color, 1.0);
}