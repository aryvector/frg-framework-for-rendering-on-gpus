#include "Pch.hpp"   // the standard library, for this module (frg/src/Profiling/Pch.hpp)
#include <Profiling/Timestamps.hpp>

#include <Devices/Device.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Profiling
{

//@@ step 7
double ElapsedNanoseconds(uint64_t begin, uint64_t end, const TimestampProperties& props) noexcept
{
    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << props.validBits) - 1ull;
    const uint64_t delta = ((end & mask) - (begin & mask)) & mask;   // modulo 2^validBits: a wrap in between still counts
    return double(delta) * double(props.period);
}
//@@ end

//@@ step 8
Result<TimestampProperties> QueryTimestampProperties(VkPhysicalDevice physical, uint32_t queueFamily)
{
    uint32_t count = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());
    if (queueFamily >= count)
        return Error(ErrorCode::InvalidArgument, "queue family " + std::to_string(queueFamily) + " does not exist");
    if (families[queueFamily].timestampValidBits == 0u)
        return Error(ErrorCode::FeatureUnsupported, "queue family " + std::to_string(queueFamily) + " writes no timestamps");
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical, &properties);
    return TimestampProperties{properties.limits.timestampPeriod, families[queueFamily].timestampValidBits};
}
//@@ end

//@@ step 9
void GpuTimer::PoolDeleter::operator()(VkQueryPool handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyQueryPool(owner, handle, nullptr);
}

Result<GpuTimer> GpuTimer::Create(const Device& device, uint32_t regions, const TimestampProperties& props)
{
    if (regions == 0u) return Error(ErrorCode::InvalidArgument, "a timer of 0 regions");
    VkQueryPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    info.queryType = VK_QUERY_TYPE_TIMESTAMP;
    info.queryCount = 2u * regions;   // a begin and an end for each region
    VkQueryPool pool = VK_NULL_HANDLE;
    const VkResult r = vkCreateQueryPool(device.Handle(), &info, nullptr, &pool);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateQueryPool", r);
    GpuTimer timer;
    timer.pool_ = UniqueHandle<VkQueryPool, PoolDeleter>(pool, PoolDeleter{device.Handle()});
    timer.device_ = device.Handle();
    timer.regions_ = regions;
    timer.props_ = props;
    return timer;
}

VkQueryPool GpuTimer::Handle() const noexcept { return pool_.Get(); }
uint32_t GpuTimer::Regions() const noexcept { return regions_; }

void GpuTimer::Reset(VkCommandBuffer cmd) const
{
    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, 2u * regions_);
}

void GpuTimer::Begin(VkCommandBuffer cmd, uint32_t region) const
{
    FRG_ASSERT(region < regions_, "a region past the timer's last");
    if (region >= regions_) return;   // past the pool: nothing recorded, under a handler that lets the program go on
    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, pool_.Get(), 2u * region);
}

void GpuTimer::End(VkCommandBuffer cmd, uint32_t region) const
{
    FRG_ASSERT(region < regions_, "a region past the timer's last");
    if (region >= regions_) return;   // past the pool: nothing recorded, under a handler that lets the program go on
    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, pool_.Get(), 2u * region + 1u);
}
//@@ end

//@@ step 10
Result<std::vector<std::optional<double>>> GpuTimer::Read() const
{
    // Each query: its value, then its availability, 64 bits each.
    std::vector<uint64_t> words(4u * regions_);
    const VkResult r = vkGetQueryPoolResults(device_, pool_.Get(), 0u, 2u * regions_, words.size() * sizeof(uint64_t),
                                             words.data(), 2u * sizeof(uint64_t),
                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);
    std::vector<std::optional<double>> times(regions_);
    for (uint32_t k = 0; k < regions_; ++k)
    {
        const uint64_t* begin = &words[4u * k];
        const uint64_t* end = &words[4u * k + 2u];
        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);
    }
    return times;
}
//@@ end

//@@ step 11
std::vector<std::string> ValidateTimings(const std::vector<TimedRegion>& regions, double frameNanoseconds)
{
    std::vector<std::string> problems;
    for (const TimedRegion& region : regions)
    {
        if (region.nanoseconds <= 0.0)
            problems.push_back(region.name + ": not a duration; the query was probably never written");
        else if (region.nanoseconds > frameNanoseconds)
            problems.push_back(region.name + ": longer than the frame containing it; suspect a counter wrap");
    }
    return problems;
}

double SmoothedEstimate(std::optional<double> previous, double sample, double alpha) noexcept
{
    if (!previous) return sample;   // nothing to blend with
    return *previous + alpha * (sample - *previous);
}
//@@ end

} // namespace FRG::Profiling
