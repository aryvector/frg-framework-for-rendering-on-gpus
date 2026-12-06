// The shader binding table: the device's limits read, the table laid out, checked and filled.
#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/ShaderBindingTable.hpp>



namespace FRG::RayTracing
{

//@@ step 8
namespace
{
// v rounded up to a multiple of a; an alignment of 0 is taken as 1.
VkDeviceSize SbtAlign(VkDeviceSize v, VkDeviceSize a) noexcept
{
    return a > 1u ? (v + a - 1u) / a * a : v;
}
} // namespace

SbtLimits QuerySbtLimits(VkPhysicalDevice physicalDevice)
{
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{};
    rt.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &rt;
    vkGetPhysicalDeviceProperties2(physicalDevice, &p2);
    SbtLimits l;
    l.handleSize = rt.shaderGroupHandleSize;
    l.handleAlignment = rt.shaderGroupHandleAlignment;
    l.baseAlignment = rt.shaderGroupBaseAlignment;
    l.maxStride = rt.maxShaderGroupStride;
    return l;
}

VkStridedDeviceAddressRegionKHR StridedRegion(const SbtRegion& region, VkDeviceAddress tableAddress) noexcept
{
    if (region.size == 0u) return {0u, 0u, 0u};
    return {tableAddress + region.offset, region.stride, region.size};
}
//@@ end

//@@ step 9
SbtLayout PlanSbt(const SbtLimits& limits, uint32_t missCount, uint32_t hitCount, uint32_t callableCount,
                  uint32_t recordDataBytes) noexcept
{
    SbtLayout layout;
    const VkDeviceSize stride = SbtAlign(VkDeviceSize(limits.handleSize) + recordDataBytes, limits.handleAlignment);
    const VkDeviceSize first = SbtAlign(stride, limits.baseAlignment);
    layout.raygen = {0u, first, first};
    VkDeviceSize end = first;
    // Each region on the base alignment after the one before; a region of no records keeps size 0.
    auto place = [&](SbtRegion& region, uint32_t count) {
        region.offset = SbtAlign(end, limits.baseAlignment);
        region.stride = stride;
        region.size = VkDeviceSize(count) * stride;
        if (count > 0u) end = region.offset + region.size;
    };
    place(layout.miss, missCount);
    place(layout.hit, hitCount);
    place(layout.callable, callableCount);
    layout.totalSize = end;
    return layout;
}
//@@ end

//@@ step 10
std::vector<std::string> ValidateSbt(const SbtLayout& layout, const SbtLimits& limits, VkDeviceAddress tableAddress)
{
    if (limits.handleSize == 0u) return {"shaderGroupHandleSize is 0: the limits were never read"};
    std::vector<std::string> problems;
    struct Rules { const SbtRegion& region; const char* name; const char* address; const char* multiple; const char* most; };
    const Rules regions[] = {
        {layout.raygen, "ray generation", "pRayGenShaderBindingTable-03682", nullptr, nullptr},
        {layout.miss, "miss", "pMissShaderBindingTable-03685", "stride-03686", "stride-04029"},
        {layout.hit, "hit", "pHitShaderBindingTable-03689", "stride-03690", "stride-04035"},
        {layout.callable, "callable", "pCallableShaderBindingTable-03693", "stride-03694", "stride-04041"}};
    for (const Rules& r : regions)
    {
        if (r.region.size == 0u) continue;
        const std::string name = r.name, stride = std::to_string(r.region.stride);
        const VkDeviceSize past = limits.baseAlignment > 1u ? (tableAddress + r.region.offset) % limits.baseAlignment : 0u;
        if (past != 0u)
            problems.push_back("the " + name + " region starts " + std::to_string(past) + " bytes past a multiple of "
                               "shaderGroupBaseAlignment, " + std::to_string(limits.baseAlignment) + " (VUID-vkCmdTraceRaysKHR-" +
                               r.address + ")");
        if (r.multiple && limits.handleAlignment > 1u && r.region.stride % limits.handleAlignment != 0u)
            problems.push_back("the " + name + " stride " + stride + " is not a multiple of shaderGroupHandleAlignment, " +
                               std::to_string(limits.handleAlignment) + " (VUID-vkCmdTraceRaysKHR-" + r.multiple + ")");
        if (r.most && r.region.stride > limits.maxStride)
            problems.push_back("the " + name + " stride " + stride + " exceeds maxShaderGroupStride, " +
                               std::to_string(limits.maxStride) + " (VUID-vkCmdTraceRaysKHR-" + r.most + ")");
        const VkDeviceSize end = r.region.offset + r.region.size;
        if (end > layout.totalSize)
            problems.push_back("the " + name + " region ends at byte " + std::to_string(end) + ", past the table's " +
                               std::to_string(layout.totalSize) + " (VUID-VkStridedDeviceAddressRegionKHR-size-04631)");
    }
    if (layout.raygen.size == 0u)
        problems.push_back("the ray generation region is empty: a trace reads its one record from it");
    else if (layout.raygen.size != layout.raygen.stride)
        problems.push_back("the ray generation region's size " + std::to_string(layout.raygen.size) + " is not its stride " +
                           std::to_string(layout.raygen.stride) + " (VUID-vkCmdTraceRaysKHR-size-04023)");
    return problems;
}
//@@ end

//@@ step 11
bool FillSbt(std::span<std::byte> table, const SbtLayout& layout, const SbtLimits& limits, std::span<const std::byte> handles,
             uint32_t raygen, std::span<const uint32_t> miss, std::span<const uint32_t> hit, std::span<const uint32_t> callable)
{
    if (limits.handleSize == 0u) return false;
    const size_t groups = handles.size() / limits.handleSize;
    const uint32_t first[] = {raygen};
    struct Part { const SbtRegion& region; std::span<const uint32_t> ids; };
    const Part parts[] = {{layout.raygen, first}, {layout.miss, miss}, {layout.hit, hit}, {layout.callable, callable}};
    // Every check first, so that a refusal writes nothing.
    for (const Part& p : parts)
    {
        if (p.ids.size() > 1u && p.region.stride < limits.handleSize) return false;
        for (size_t k = 0; k < p.ids.size(); ++k)
        {
            if (p.ids[k] >= groups) return false;
            const VkDeviceSize end = k * p.region.stride + limits.handleSize;
            if (end > p.region.size || p.region.offset + end > table.size()) return false;
        }
    }
    for (const Part& p : parts)
        for (size_t k = 0; k < p.ids.size(); ++k)
            std::memcpy(&table[p.region.offset + k * p.region.stride], &handles[size_t(p.ids[k]) * limits.handleSize],
                        limits.handleSize);
    return true;
}
//@@ end

} // namespace FRG::RayTracing
