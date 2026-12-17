#include "Pch.hpp"   // the standard library, for this module (frg/src/Rasterizer/Pch.hpp)
#include <Rasterizer/ConservativeRasterization.hpp>



namespace FRG::Rasterizer
{

//@@ step 6
ConservativeSupport QueryConservative(VkPhysicalDevice physical)
{
    ConservativeSupport support;
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    for (const VkExtensionProperties& e : extensions)
        if (std::strcmp(e.extensionName, VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME) == 0) support.extension = true;
    if (!support.extension) return support;
    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};
    c.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONSERVATIVE_RASTERIZATION_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    properties.pNext = &c;
    vkGetPhysicalDeviceProperties2(physical, &properties);
    support.primitiveOverestimationSize = c.primitiveOverestimationSize;
    support.maxExtraPrimitiveOverestimationSize = c.maxExtraPrimitiveOverestimationSize;
    support.extraPrimitiveOverestimationSizeGranularity = c.extraPrimitiveOverestimationSizeGranularity;
    support.primitiveUnderestimation = c.primitiveUnderestimation == VK_TRUE;
    support.conservativePointAndLineRasterization = c.conservativePointAndLineRasterization == VK_TRUE;
    support.degenerateTrianglesRasterized = c.degenerateTrianglesRasterized == VK_TRUE;
    support.fullyCoveredFragmentShaderInputVariable = c.fullyCoveredFragmentShaderInputVariable == VK_TRUE;
    return support;
}
//@@ end

//@@ step 7
std::vector<std::string> ValidateConservative(const ConservativeSupport& support, VkConservativeRasterizationModeEXT mode,
                                              float extraSize, VkPrimitiveTopology topology)
{
    std::vector<std::string> problems;
    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return problems;   // nothing asked of the device
    if (!support.extension)
        problems.push_back("the device lacks VK_EXT_conservative_rasterization; layer 1.4.357 does not say so");
    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both
        problems.push_back("an extra size of " + std::to_string(extraSize) + ", outside 0 to " +
                           std::to_string(support.maxExtraPrimitiveOverestimationSize) +
                           " (VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769)");
    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT && !support.primitiveUnderestimation)
        problems.push_back("underestimation, which the device does not support (primitiveUnderestimation)");
    const bool pointsOrLines = topology == VK_PRIMITIVE_TOPOLOGY_POINT_LIST || topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST ||
                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP ||
                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY ||
                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY;
    if (pointsOrLines && !support.conservativePointAndLineRasterization)
        problems.push_back("points or lines, which the device rasterizes conservatively only with "
                           "conservativePointAndLineRasterization (VUID-VkGraphicsPipelineCreateInfo-"
                           "conservativePointAndLineRasterization-08892)");
    return problems;
}

VkPipelineRasterizationConservativeStateCreateInfoEXT ConservativeState(VkConservativeRasterizationModeEXT mode,
                                                                        float extraSize) noexcept
{
    VkPipelineRasterizationConservativeStateCreateInfoEXT state{};
    state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT;
    state.conservativeRasterizationMode = mode;
    state.extraPrimitiveOverestimationSize = extraSize;
    return state;
}
//@@ end

//@@ step 8
namespace
{
// The triangle's and the square's extents along axis (ax, ay); separated when they do not overlap, touching counts.
bool Separated(const double v[6], double x0, double y0, double x1, double y1, double ax, double ay)
{
    double tmin = 1e300, tmax = -1e300;
    for (int k = 0; k < 3; ++k)
    {
        const double p = v[2 * k] * ax + v[2 * k + 1] * ay;
        tmin = std::min(tmin, p);
        tmax = std::max(tmax, p);
    }
    const double corners[4] = {x0 * ax + y0 * ay, x1 * ax + y0 * ay, x0 * ax + y1 * ay, x1 * ax + y1 * ay};
    const double smin = *std::min_element(corners, corners + 4), smax = *std::max_element(corners, corners + 4);
    return tmax < smin || smax < tmin;
}
} // namespace

bool OverestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y, float grow) noexcept
{
    const double v[6] = {triangle[0], triangle[1], triangle[2], triangle[3], triangle[4], triangle[5]};
    const double x0 = double(x) - grow, y0 = double(y) - grow, x1 = double(x) + 1.0 + grow, y1 = double(y) + 1.0 + grow;
    if (Separated(v, x0, y0, x1, y1, 1.0, 0.0) || Separated(v, x0, y0, x1, y1, 0.0, 1.0)) return false;   // the square's axes
    for (int e = 0; e < 3; ++e)                                                                           // each edge's normal
    {
        const double ex = v[(2 * e + 2) % 6] - v[2 * e], ey = v[(2 * e + 3) % 6] - v[2 * e + 1];
        if (Separated(v, x0, y0, x1, y1, -ey, ex)) return false;
    }
    return true;
}

bool UnderestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y) noexcept
{
    const double v[6] = {triangle[0], triangle[1], triangle[2], triangle[3], triangle[4], triangle[5]};
    auto inside = [&](double qx, double qy) {   // on the same side of all three edges, or on one
        double s[3];
        for (int e = 0; e < 3; ++e)
            s[e] = (v[(2 * e + 2) % 6] - v[2 * e]) * (qy - v[2 * e + 1]) - (v[(2 * e + 3) % 6] - v[2 * e + 1]) * (qx - v[2 * e]);
        return (s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0) || (s[0] <= 0.0 && s[1] <= 0.0 && s[2] <= 0.0);
    };
    return inside(x, y) && inside(x + 1.0, y) && inside(x, y + 1.0) && inside(x + 1.0, y + 1.0);
}

uint32_t CountCovered(std::span<const float, 6> triangle, uint32_t width, uint32_t height,
                      VkConservativeRasterizationModeEXT mode, float grow) noexcept
{
    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return 0u;
    uint32_t covered = 0u;
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x)
            covered += (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT ? OverestimateCovers(triangle, x, y, grow)
                                                                                    : UnderestimateCovers(triangle, x, y))
                           ? 1u : 0u;
    return covered;
}
//@@ end

} // namespace FRG::Rasterizer
