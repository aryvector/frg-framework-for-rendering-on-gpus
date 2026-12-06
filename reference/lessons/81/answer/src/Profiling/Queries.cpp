#include "Pch.hpp"   // the standard library, for this module (frg/src/Profiling/Pch.hpp)
#include <Profiling/Queries.hpp>

#include <Devices/Device.hpp>
#include <Resources/Buffer.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Profiling
{

//@@ step 7
uint32_t StatisticsCount(VkQueryPipelineStatisticFlags flags) noexcept
{
    return static_cast<uint32_t>(std::popcount(flags));
}

std::optional<uint32_t> StatisticIndex(VkQueryPipelineStatisticFlags flags, VkQueryPipelineStatisticFlagBits statistic) noexcept
{
    if ((flags & statistic) == 0u) return std::nullopt;
    return StatisticsCount(flags & (statistic - 1u));   // the values of the bits below it come first
}

const char* StatisticName(VkQueryPipelineStatisticFlagBits statistic) noexcept
{
    switch (statistic)
    {
    case VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT: return "input assembly vertices";
    case VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT: return "input assembly primitives";
    case VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT: return "vertex shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_INVOCATIONS_BIT: return "geometry shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_GEOMETRY_SHADER_PRIMITIVES_BIT: return "geometry shader primitives";
    case VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT: return "clipping invocations";
    case VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT: return "clipping primitives";
    case VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT: return "fragment shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_CONTROL_SHADER_PATCHES_BIT: return "tessellation control shader patches";
    case VK_QUERY_PIPELINE_STATISTIC_TESSELLATION_EVALUATION_SHADER_INVOCATIONS_BIT:
        return "tessellation evaluation shader invocations";
    case VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT: return "compute shader invocations";
    default: return "unknown";
    }
}
//@@ end

//@@ step 8
void QueryPool::PoolDeleter::operator()(VkQueryPool handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyQueryPool(owner, handle, nullptr);
}

namespace
{
Result<VkQueryPool> MakePool(const Device& device, VkQueryType type, uint32_t count, VkQueryPipelineStatisticFlags statistics)
{
    VkQueryPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    info.queryType = type;
    info.queryCount = count;
    info.pipelineStatistics = statistics;
    VkQueryPool pool = VK_NULL_HANDLE;
    const VkResult r = vkCreateQueryPool(device.Handle(), &info, nullptr, &pool);
    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateQueryPool", r);
    return pool;
}
} // namespace

Result<QueryPool> QueryPool::CreateOcclusion(const Device& device, uint32_t count)
{
    if (count == 0u) return Error(ErrorCode::InvalidArgument, "a pool of 0 queries");
    Result<VkQueryPool> pool = MakePool(device, VK_QUERY_TYPE_OCCLUSION, count, 0u);
    if (!pool) return pool.GetError();
    QueryPool out;
    out.pool_ = UniqueHandle<VkQueryPool, PoolDeleter>(*pool, PoolDeleter{device.Handle()});
    out.device_ = device.Handle();
    out.type_ = VK_QUERY_TYPE_OCCLUSION;
    out.count_ = count;
    out.values_ = 1u;
    return out;
}

Result<QueryPool> QueryPool::CreateStatistics(const Device& device, uint32_t count, VkQueryPipelineStatisticFlags statistics)
{
    if (count == 0u) return Error(ErrorCode::InvalidArgument, "a pool of 0 queries");
    if (statistics == 0u) return Error(ErrorCode::InvalidArgument, "a statistics query of no statistics");
    VkPhysicalDeviceFeatures features;
    vkGetPhysicalDeviceFeatures(device.PhysicalHandle(), &features);
    if (!features.pipelineStatisticsQuery)
        return Error(ErrorCode::FeatureUnsupported, "the GPU does not have the pipelineStatisticsQuery feature");
    Result<VkQueryPool> pool = MakePool(device, VK_QUERY_TYPE_PIPELINE_STATISTICS, count, statistics);
    if (!pool) return pool.GetError();
    QueryPool out;
    out.pool_ = UniqueHandle<VkQueryPool, PoolDeleter>(*pool, PoolDeleter{device.Handle()});
    out.device_ = device.Handle();
    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;
    out.count_ = count;
    out.values_ = StatisticsCount(statistics);
    return out;
}

VkQueryPool QueryPool::Handle() const noexcept { return pool_.Get(); }
uint32_t QueryPool::Count() const noexcept { return count_; }
uint32_t QueryPool::ValuesPerQuery() const noexcept { return values_; }
//@@ end

//@@ step 9
bool IsVisible(const std::optional<uint64_t>& samples, uint64_t threshold) noexcept
{
    if (!samples) return true;   // no answer yet: draw it rather than leave a hole
    return *samples >= threshold;
}
//@@ end

//@@ step 10
void QueryPool::Reset(VkCommandBuffer cmd) const
{
    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, count_);
}

void QueryPool::Begin(VkCommandBuffer cmd, uint32_t query, bool precise) const
{
    if (query >= count_)
    {
        FRG_ASSERT(query < count_, "Begin: a query past the pool's last");
        return;   // nothing recorded: Vulkan never sees a query that is not there
    }
    FRG_ASSERT(!precise || type_ == VK_QUERY_TYPE_OCCLUSION, "Begin: PRECISE asked of a statistics query");
    const bool exact = precise && type_ == VK_QUERY_TYPE_OCCLUSION;   // only an occlusion query takes the flag
    vkCmdBeginQuery(cmd, pool_.Get(), query, exact ? VkQueryControlFlags(VK_QUERY_CONTROL_PRECISE_BIT) : VkQueryControlFlags(0u));
}

void QueryPool::End(VkCommandBuffer cmd, uint32_t query) const
{
    if (query >= count_)
    {
        FRG_ASSERT(query < count_, "End: a query past the pool's last");
        return;
    }
    vkCmdEndQuery(cmd, pool_.Get(), query);
}

Result<std::vector<std::optional<std::vector<uint64_t>>>> QueryPool::Read() const
{
    const uint32_t stride = values_ + 1u;   // the values, then the availability
    std::vector<uint64_t> words(size_t(stride) * count_);
    const VkResult r = vkGetQueryPoolResults(device_, pool_.Get(), 0u, count_, words.size() * sizeof(uint64_t), words.data(),
                                             stride * sizeof(uint64_t),
                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);
    std::vector<std::optional<std::vector<uint64_t>>> results(count_);
    for (uint32_t q = 0; q < count_; ++q)
    {
        const uint64_t* at = &words[size_t(stride) * q];
        if (at[values_] != 0u) results[q] = std::vector<uint64_t>(at, at + values_);
    }
    return results;
}
//@@ end

//@@ step 11
VkDeviceSize QueryPool::ResultStride() const noexcept
{
    return VkDeviceSize(values_ + 1u) * sizeof(uint64_t);   // the values, then the availability
}

void QueryPool::RecordCopyResults(VkCommandBuffer cmd, const Resources::Buffer& buffer, VkDeviceSize offset,
                                  uint32_t firstQuery, uint32_t count) const
{
    const uint32_t n = (count == kToTheLast && firstQuery < count_) ? count_ - firstQuery : count;
    const bool inPool = firstQuery < count_ && n >= 1u && n <= count_ - firstQuery;
    const bool aligned = offset % 8u == 0u;
    const VkDeviceSize bytes = ResultStride() * n;
    const bool fits = offset <= buffer.Size() && bytes <= buffer.Size() - offset;   // no sum that could wrap
    const bool writable = (buffer.Usage() & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0u;
    FRG_ASSERT(inPool, "RecordCopyResults: no query, or a query past the pool's last");
    FRG_ASSERT(aligned, "RecordCopyResults: an offset that is not a multiple of 8");
    FRG_ASSERT(!inPool || fits, "RecordCopyResults: the results do not fit in the buffer from the offset");
    FRG_ASSERT(writable, "RecordCopyResults: a buffer made without VK_BUFFER_USAGE_TRANSFER_DST_BIT");
    if (!inPool || !aligned || !fits || !writable) return;   // nothing recorded: Vulkan never sees a broken copy
    // Read's layout and flags, and WAIT: the GPU waits for each answer, as the CPU's Read must not.
    vkCmdCopyQueryPoolResults(cmd, pool_.Get(), firstQuery, n, buffer.Handle(), offset, ResultStride(),
                              VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT);
}
//@@ end

} // namespace FRG::Profiling
