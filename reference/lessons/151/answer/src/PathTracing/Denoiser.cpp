// The denoiser pass: the a-trous kernel and its gaps; how much a tap counts by depth and by normal; one pass over an
// image; and what a denoiser's images cost.
#include "Pch.hpp"   // the standard library, for this module (frg/src/PathTracing/Pch.hpp)
#include <PathTracing/Denoiser.hpp>

using namespace FRG::RayTracing;

namespace FRG::PathTracing
{

//@@ step 8
uint32_t ATrousStepWidth(uint32_t iteration) noexcept
{
    return 1u << iteration;                                          // 1, 2, 4, 8, 16
}

float ATrousWeight(int dx, int dy) noexcept
{
    if (dx < -2 || dx > 2 || dy < -2 || dy > 2) return 0.0f;         // outside the 5 x 5 footprint
    return kB3Spline[size_t(dx + 2)] * kB3Spline[size_t(dy + 2)];
}
//@@ end

//@@ step 9
float DepthWeight(float depthP, float depthQ, float depthGradient, float pixelDistance, float sigmaDepth) noexcept
{
    const float expected = std::max(std::fabs(depthGradient) * pixelDistance, 1e-4f);   // the change a slope explains
    return std::exp(-std::fabs(depthP - depthQ) / (sigmaDepth * expected));
}

float NormalWeight(Vec3 nP, Vec3 nQ, float sigmaNormal) noexcept
{
    const float facing = nP[0] * nQ[0] + nP[1] * nQ[1] + nP[2] * nQ[2];
    return std::pow(std::max(0.0f, facing), sigmaNormal);             // facing away: 0, not borrowed from the back
}
//@@ end

//@@ step 10
void ATrousIteration(std::span<const float> in, std::span<float> out, uint32_t width, uint32_t height, uint32_t iteration,
                     const DenoiserGuides* guides) noexcept
{
    const int step = int(ATrousStepWidth(iteration));
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x)
        {
            const size_t p = size_t(y) * width + x;
            float sum = 0.0f, weights = 0.0f;
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx)
                {
                    const int qx = int(x) + dx * step, qy = int(y) + dy * step;
                    if (qx < 0 || qy < 0 || qx >= int(width) || qy >= int(height)) continue;   // outside: skipped
                    const size_t q = size_t(qy) * width + size_t(qx);
                    float weight = ATrousWeight(dx, dy);
                    if (guides)
                    {
                        const float distance = std::sqrt(float(dx * dx + dy * dy)) * float(step);
                        weight *= DepthWeight(guides->depth[p], guides->depth[q], guides->depthGradient[p], distance, guides->sigmaDepth)
                                * NormalWeight(guides->normal[p], guides->normal[q], guides->sigmaNormal);
                    }
                    sum += weight * in[q];
                    weights += weight;
                }
            out[p] = sum / weights;                                   // the weights actually used, not 1
        }
}
//@@ end

//@@ step 11
DenoiserPlan PlanDenoiser(VkExtent2D extent, uint32_t iterations) noexcept
{
    DenoiserPlan plan;
    plan.extent = extent;
    plan.iterations = std::min(iterations, 8u);
    for (uint32_t i = 0; i < plan.iterations; ++i) plan.stepWidths[i] = ATrousStepWidth(i);
    const uint64_t pixels = uint64_t(extent.width) * extent.height;
    plan.pingPongBytes = pixels * 16u;                                // two RGBA16F images
    plan.historyBytes = pixels * 8u;                                  // RGBA16F
    plan.momentsBytes = pixels * 8u;                                  // RG32F
    plan.historyLengthBytes = pixels * 2u;                            // R16_UINT
    plan.guideBytes = pixels * 8u;                                    // depth R32F and a normal RG16
    plan.totalBytes = plan.pingPongBytes + plan.historyBytes + plan.momentsBytes + plan.historyLengthBytes + plan.guideBytes;
    return plan;
}
//@@ end

} // namespace FRG::PathTracing
