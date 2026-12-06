//@@ step 15
#version 450

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec3 surfaceAlbedo;
layout(location = 3) flat in float surfaceEmission;

layout(push_constant) uniform Push
{
    mat4 viewProjection;
    uint term;   // 0 L_e, 1 f, 2 L_i, 3 cos(theta), 4 the lamp's solid angle, 5 L_o
} push;

layout(location = 0) out vec4 colour;
//@@ step 18

const float kPi = 3.14159265358979;
//@@ step 17

// The lamp: a square 0.5 across at y = 1.99, facing down, of radiance kLamp. The integral over the hemisphere becomes
// one over the lamp's area: a direction is a point of the lamp, and dw = cos(theta') dA / r^2.
const vec3  kLampCentre = vec3(0.0, 1.99, 0.0);
const float kLampHalf   = 0.25;
const vec3  kLampNormal = vec3(0.0, -1.0, 0.0);
//@@ step 16
const vec3  kLamp       = vec3(40.0, 36.0, 28.0);   // the lamp's radiance
//@@ step 17
const int   kSide       = 4;             // 4 x 4 points of the lamp, one in the middle of each cell
//@@ step 16
const float kShow       = 1.0 / 40.0;    // radiance to the screen in the views of L_e and L_i
//@@ step 17
const float kShowAngle  = 4.0;           // steradians to the screen in the view of the solid angle
//@@ step 18

// The two balls, for the shadows: centre and radius, as the app builds them.
const vec4 kBalls[2] = vec4[2](vec4(-0.40, 0.50, -0.30, 0.50), vec4(0.45, 0.33, 0.35, 0.33));

// Whether the segment from p to q passes into a ball on the way: its entry point between them.
bool Blocked(vec3 p, vec3 q)
{
    const vec3 d = q - p;
    for (int i = 0; i < 2; ++i)
    {
        const vec3  m = p - kBalls[i].xyz;
        const float a = dot(d, d), b = dot(m, d), c = dot(m, m) - kBalls[i].w * kBalls[i].w;
        const float disc = b * b - a * c;
        if (disc <= 0.0)
            continue;
        const float t = (-b - sqrt(disc)) / a;   // where it enters
        if (t > 1e-4 && t < 1.0)
            return true;
    }
    return false;
}
//@@ step 15

void main()
{
//@@ step 15 until 16
    // For now every view shows the surface's albedo.
    colour = vec4(surfaceAlbedo, 1.0);
//@@ step 16
    const vec3 emitted = surfaceEmission * kLamp;   // L_e
//@@ step 18
    const vec3 f       = surfaceAlbedo / kPi;       // the BRDF of a matte surface
//@@ step 16
    if (surfaceEmission > 0.0)
    {
        // The lamp itself: it gives off light and reflects none.
        const vec3 shown[6] = vec3[6](emitted * kShow, vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0), emitted);
        colour = vec4(shown[push.term], 1.0);
        return;
    }
//@@ step 16 until 17

    // For now the two terms that need no lamp: what the surface gives off (nothing), and f, shown times pi.
    const vec3 shown[6] = vec3[6](emitted * kShow, surfaceAlbedo, vec3(0.0), vec3(0.0), vec3(0.0), emitted);
    colour = vec4(shown[push.term], 1.0);
//@@ step 17

    const vec3  n    = normalize(worldNormal);   // the corners' normals, blended: shorter than 1 between them
    const float area = 4.0 * kLampHalf * kLampHalf;
//@@ step 17 until 18
    float cosines = 0.0, angle = 0.0;
//@@ step 18
    float seen = 0.0, cosines = 0.0, angle = 0.0;
    vec3  reflected = vec3(0.0);
//@@ step 17
    for (int i = 0; i < kSide; ++i)
        for (int j = 0; j < kSide; ++j)
        {
            const vec2  cell     = (vec2(i, j) + 0.5) / float(kSide) * 2.0 - 1.0;
            const vec3  q        = kLampCentre + kLampHalf * vec3(cell.x, 0.0, cell.y);
            const vec3  toLamp   = q - worldPosition;
            const float r2       = dot(toLamp, toLamp);
            const vec3  l        = toLamp / sqrt(r2);
            const float cosTheta = max(dot(n, l), 0.0);              // Lambert's cosine (Lesson 09)
            const float cosLamp  = max(dot(kLampNormal, -l), 0.0);   // the lamp seen at a slant is smaller
            const float dw       = cosLamp * (area / float(kSide * kSide)) / r2;
//@@ step 18
            const float visible  = (dot(n, l) > 0.0 && !Blocked(worldPosition, q)) ? 1.0 : 0.0;   // above the horizon, in sight
            seen      += visible;
//@@ step 17
            cosines   += cosTheta;
            angle     += dw;
//@@ step 18
            reflected += f * kLamp * visible * cosTheta * dw;
//@@ step 17
        }
    const float points = float(kSide * kSide);
//@@ step 17 until 18
    const vec3 shown[6] = vec3[6](emitted * kShow, surfaceAlbedo, vec3(0.0), vec3(cosines / points),
                                  vec3(angle * kShowAngle), emitted);
//@@ step 18
    const vec3 shown[6] = vec3[6](emitted * kShow, surfaceAlbedo, kLamp * kShow * (seen / points), vec3(cosines / points),
                                  vec3(angle * kShowAngle), emitted + reflected);
//@@ step 17
    colour = vec4(shown[push.term], 1.0);
//@@ step 15
}
