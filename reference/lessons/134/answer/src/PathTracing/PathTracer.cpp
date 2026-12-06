// Path tracer scaffolding: a camera, a bounce loop, the furnace's exact answer, and the plan of a frame.
#include "Pch.hpp"   // the standard library, for this module (frg/src/PathTracing/Pch.hpp)
#include <PathTracing/PathTracer.hpp>

using namespace FRG::Pipelines;
using namespace FRG::RayTracing;

namespace FRG::PathTracing
{

//@@ step 8
namespace
{
Vec3 Add(Vec3 a, Vec3 b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
Vec3 Scale(Vec3 a, float s) { return {a[0] * s, a[1] * s, a[2] * s}; }
Vec3 Multiply(Vec3 a, Vec3 b) { return {a[0] * b[0], a[1] * b[1], a[2] * b[2]}; }
Vec3 Cross(Vec3 a, Vec3 b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
Vec3 Normalize(Vec3 a) { return Scale(a, 1.0f / std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])); }
} // namespace

Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX, float jitterY) noexcept
{
    const Vec3 right = Normalize(Cross(camera.forward, camera.up));
    const Vec3 trueUp = Cross(right, camera.forward);                  // at right angles to both, whatever up was
    const float t = std::tan(camera.verticalFovDegrees * 3.14159265358979f / 360.0f);   // tan of half the field
    const float u = (2.0f * (float(x) + jitterX) / float(extent.width) - 1.0f) * t * float(extent.width) / float(extent.height);
    const float v = (1.0f - 2.0f * (float(y) + jitterY) / float(extent.height)) * t;     // row 0 at the top
    return {camera.position, Normalize(Add(camera.forward, Add(Scale(right, u), Scale(trueUp, v))))};
}
//@@ end

//@@ step 9
Vec3 PathRadiance(std::span<const Bounce> steps, Vec3 sky, uint32_t maxBounces) noexcept
{
    Vec3 throughput{1.0f, 1.0f, 1.0f}, radiance{0.0f, 0.0f, 0.0f};
    const size_t count = std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);
    for (size_t i = 0; i < count; ++i)
    {
        if (!steps[i].hit)
        {
            radiance = Add(radiance, Multiply(throughput, sky));        // the path escapes: the sky, and it is over
            break;
        }
        radiance = Add(radiance, Multiply(throughput, steps[i].emission));
        throughput = Multiply(throughput, steps[i].albedo);
    }
    return radiance;
}

Vec3 FurnaceRadiance(Vec3 emission, Vec3 albedo, uint32_t maxBounces) noexcept
{
    Vec3 r{};
    const float steps = float(maxBounces) + 1.0f;                        // in float: maxBounces + 1u would wrap at 2^32 - 1
    for (int k = 0; k < 3; ++k)
        r[k] = albedo[k] == 1.0f ? emission[k] * steps
                                 : emission[k] * (1.0f - std::pow(albedo[k], steps)) / (1.0f - albedo[k]);
    return r;
}
//@@ end

//@@ step 10
PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, DispatchSize local) noexcept
{
    PathTracerPlan plan;
    plan.extent = extent;
    plan.samplesPerPixel = samplesPerPixel;
    plan.maxBounces = maxBounces;
    plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * samplesPerPixel * (uint64_t(maxBounces) + 1u);
    plan.accumulationBytes = uint64_t(extent.width) * extent.height * 16u;
    plan.groups = DispatchFor({extent.width, extent.height, 1u}, local);
    return plan;
}
//@@ end

} // namespace FRG::PathTracing
