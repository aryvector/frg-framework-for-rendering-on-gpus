#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/Compute.hpp>



namespace FRG::Pipelines
{
//@@ step 9
DispatchSize DispatchFor(DispatchSize problem, DispatchSize localSize) noexcept
{
    // Divide, then add one for a remainder: (n + local - 1) / local would wrap for n within local of 2^32.
    auto groups = [](uint32_t items, uint32_t local) -> uint32_t
    {
        if (local == 0u)
            return 0u;                                          // no work per group: no groups
        return items / local + (items % local != 0u ? 1u : 0u);
    };
    return DispatchSize{groups(problem.x, localSize.x), groups(problem.y, localSize.y), groups(problem.z, localSize.z)};
}
//@@ end

//@@ step 10
ComputeLimits QueryComputeLimits(VkPhysicalDevice physical) noexcept
{
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(physical, &properties);
    const VkPhysicalDeviceLimits& l = properties.limits;
    ComputeLimits limits;
    for (int axis = 0; axis < 3; ++axis)
    {
        limits.maxWorkGroupCount[axis] = l.maxComputeWorkGroupCount[axis];
        limits.maxWorkGroupSize[axis] = l.maxComputeWorkGroupSize[axis];
    }
    limits.maxWorkGroupInvocations = l.maxComputeWorkGroupInvocations;
    limits.maxSharedMemorySize = l.maxComputeSharedMemorySize;
    return limits;
}
//@@ end

//@@ step 11
std::vector<std::string> ValidateDispatch(DispatchSize groups, DispatchSize localSize, const ComputeLimits& limits)
{
    static const char* const kAxis[3] = {"x", "y", "z"};
    static const char* const kCountVuid[3] = {"groupCountX-00386", "groupCountY-00387", "groupCountZ-00388"};
    static const char* const kSizeVuid[3] = {"x-06429", "y-06430", "z-06431"};
    const uint32_t count[3] = {groups.x, groups.y, groups.z};
    const uint32_t size[3] = {localSize.x, localSize.y, localSize.z};
    std::vector<std::string> problems;                          // every one, not the first
    for (int i = 0; i < 3; ++i)
        if (count[i] > limits.maxWorkGroupCount[i])
            problems.push_back(std::string("group count ") + kAxis[i] + " " + std::to_string(count[i]) +
                               " is more than maxComputeWorkGroupCount[" + std::to_string(i) + "], " +
                               std::to_string(limits.maxWorkGroupCount[i]) + " (VUID-vkCmdDispatch-" + kCountVuid[i] + ")");
    for (int i = 0; i < 3; ++i)
        if (size[i] > limits.maxWorkGroupSize[i])
            problems.push_back(std::string("local size ") + kAxis[i] + " " + std::to_string(size[i]) +
                               " is more than maxComputeWorkGroupSize[" + std::to_string(i) + "], " +
                               std::to_string(limits.maxWorkGroupSize[i]) + " (VUID-RuntimeSpirv-" + kSizeVuid[i] + ")");
    const uint64_t invocations = uint64_t(localSize.x) * localSize.y * localSize.z;   // in 64 bits: 65536 x 65536 is 2^32
    if (invocations > limits.maxWorkGroupInvocations)
        problems.push_back("local size " + std::to_string(localSize.x) + " x " + std::to_string(localSize.y) + " x " +
                           std::to_string(localSize.z) + " is " + std::to_string(invocations) +
                           " invocations, more than maxComputeWorkGroupInvocations, " +
                           std::to_string(limits.maxWorkGroupInvocations) + " (VUID-RuntimeSpirv-x-06432)");
    return problems;
}

bool SharedMemoryFits(uint32_t bytesPerGroup, const ComputeLimits& limits) noexcept
{
    return bytesPerGroup <= limits.maxSharedMemorySize;        // at the limit fits (VUID-RuntimeSpirv-Workgroup-06530)
}
//@@ end
} // namespace FRG::Pipelines
