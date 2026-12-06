// Traced shadow integration: shadow rays that start off their surface at any distance from the origin.
#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/ShadowRays.hpp>



namespace FRG::RayTracing
{

//@@ step 8
Vec3 OffsetRayOrigin(Vec3 p, Vec3 n) noexcept
{
    Vec3 r{};
    for (int k = 0; k < 3; ++k)
    {
        const int32_t of = int32_t(kOffsetIntScale * n[k]);   // float steps: 256 for a normal component of 1
        // Adding to the bits of a negative float moves it away from zero, so the step's sign follows the coordinate's.
        // Added as uint32_t, where wrapping is defined: the bits of -0.0f less 256 do not fit an int32_t.
        const float stepped = std::bit_cast<float>(std::bit_cast<uint32_t>(p[k]) + uint32_t(p[k] < 0.0f ? -of : of));
        r[k] = std::fabs(p[k]) < kOffsetOrigin ? p[k] + kOffsetFloatScale * n[k] : stepped;
    }
    return r;
}
//@@ end

//@@ step 9
float OffsetLift(float magnitude) noexcept
{
    const float m = std::fabs(magnitude);
    if (m < kOffsetOrigin) return kOffsetFloatScale;
    // 256 steps away from zero, across into the next power of two if they reach it; as uint32_t, as in OffsetRayOrigin.
    return std::bit_cast<float>(std::bit_cast<uint32_t>(m) + uint32_t(kOffsetIntScale)) - m;
}

float LargestMagnitudeFor(float gap) noexcept
{
    if (!(kOffsetFloatScale < gap)) return 0.0f;
    // The lift only grows from kOffsetOrigin up, so below a power of two P it is largest just under P.
    float p = kOffsetOrigin;
    while (p < 1e30f && OffsetLift(std::nextafter(2.0f * p, 0.0f)) < gap) p *= 2.0f;
    return p;
}
//@@ end

//@@ step 10
ShadowRay MakeShadowRay(Vec3 p, Vec3 n, Vec3 light) noexcept
{
    const Vec3 toLight{light[0] - p[0], light[1] - p[1], light[2] - p[2]};
    if (n[0] * toLight[0] + n[1] * toLight[1] + n[2] * toLight[2] < 0.0f) n = {-n[0], -n[1], -n[2]};   // lit from behind
    ShadowRay ray;
    ray.origin = OffsetRayOrigin(p, n);
    const Vec3 d{light[0] - ray.origin[0], light[1] - ray.origin[1], light[2] - ray.origin[2]};
    const float distance = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    ray.direction = distance > 0.0f ? Vec3{d[0] / distance, d[1] / distance, d[2] / distance} : n;
    ray.tmin = 0.0f;
    ray.tmax = distance * (1.0f - 1e-4f);
    return ray;
}

std::vector<uint32_t> ChooseShadowedLights(const std::vector<LightCandidate>& lights, Vec3 point, uint32_t budget)
{
    std::vector<std::pair<float, uint32_t>> scored;               // intensity / distance², and the light's index
    for (uint32_t i = 0; i < lights.size(); ++i)
    {
        const Vec3& q = lights[i].position;
        const float d2 = (q[0] - point[0]) * (q[0] - point[0]) + (q[1] - point[1]) * (q[1] - point[1]) +
                         (q[2] - point[2]) * (q[2] - point[2]);
        scored.push_back({d2 > 0.0f ? lights[i].intensity / d2 : std::numeric_limits<float>::infinity(), i});
    }
    std::stable_sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<uint32_t> chosen;
    for (uint32_t k = 0; k < scored.size() && k < budget; ++k) chosen.push_back(scored[k].second);
    return chosen;
}
//@@ end

} // namespace FRG::RayTracing
