#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/PhysicalDevice.hpp>



namespace FRG::Devices
{
//@@ step 10
namespace
{
std::string VersionText(ApiVersion version)
{
    return std::to_string(version.Major()) + "." + std::to_string(version.Minor());
}

// Device types far apart, so that memory, added below in whole GiB, only breaks a tie between two of the same type:
// even the smallest gap, 10,000 (a CPU device over "other"), would take 10,001 GiB to overturn (at 10,000 they tie,
// and a tie goes to the device listed first).
int TypeScore(DeviceType type)
{
    switch (type)
    {
    case DeviceType::DiscreteGpu:   return 1000000;
    case DeviceType::IntegratedGpu: return 500000;
    case DeviceType::VirtualGpu:    return 200000;
    case DeviceType::Cpu:           return 10000;
    case DeviceType::Other:         return 0;
    }
    return 0;
}
} // namespace

DeviceVerdict ScoreDevice(const DeviceDescription& device, const DeviceRequirements& requirements)
{
    DeviceVerdict verdict;
    if (!device.apiVersion.IsVulkan())
    {
        verdict.rejectReason = "its version is not a Vulkan version (variant " + std::to_string(device.apiVersion.Variant()) + ")";
        return verdict;
    }
    if (device.apiVersion < requirements.minimumApiVersion)
    {
        verdict.rejectReason = "Vulkan " + VersionText(device.apiVersion) + ", below the " +
                               VersionText(requirements.minimumApiVersion) + " required";
        return verdict;
    }
    for (const std::string& name : requirements.requiredExtensions)
    {
        if (std::find(device.extensions.begin(), device.extensions.end(), name) == device.extensions.end())
        {
            verdict.rejectReason = "missing extension " + name;
            return verdict;
        }
    }
    if (!device.subgroupOps.Contains(requirements.requiredSubgroupOps))
    {
        verdict.rejectReason = "missing required subgroup operations";
        return verdict;
    }
    // One family that can do everything asked, all at once: graphics, and presenting and compute if needed.
    for (size_t i = 0; i < device.queueFamilies.size(); ++i)
    {
        const QueueFamilyDescription& family = device.queueFamilies[i];
        if (!family.graphics || family.queueCount == 0u)
            continue;
        if (requirements.needsPresent && !family.present)
            continue;
        if (requirements.needsCompute && !family.compute)
            continue;
        verdict.queueFamily = static_cast<uint32_t>(i);
        break;
    }
    if (!verdict.queueFamily)
    {
        verdict.rejectReason = "no queue family satisfies all requirements";
        return verdict;
    }
    verdict.suitable = true;
    verdict.score = TypeScore(device.type) + static_cast<int>(device.deviceLocalBytes >> 30);
    return verdict;
}
//@@ end

//@@ step 11
std::optional<size_t> SelectBestDevice(const std::vector<DeviceDescription>& devices, const DeviceRequirements& requirements)
{
    std::optional<size_t> best;
    int bestScore = 0;
    for (size_t i = 0; i < devices.size(); ++i)
    {
        const DeviceVerdict verdict = ScoreDevice(devices[i], requirements);
        if (!verdict.suitable)
            continue;                                  // an unsuitable device's score means nothing
        if (!best || verdict.score > bestScore)        // >, not >=: an equal score later in the list does not win
        {
            best = i;
            bestScore = verdict.score;
        }
    }
    return best;
}

std::string DescribeRejections(const std::vector<DeviceDescription>& devices, const DeviceRequirements& requirements)
{
    std::string out;
    for (const DeviceDescription& device : devices)
    {
        const DeviceVerdict verdict = ScoreDevice(device, requirements);
        out += device.name + ": " + (verdict.suitable ? std::string("suitable") : verdict.rejectReason) + "\n";
    }
    return out;
}
//@@ end
} // namespace FRG::Devices
