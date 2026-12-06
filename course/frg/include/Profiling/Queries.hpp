/**
 * @file    Queries.hpp
 * @brief   Occlusion queries, which count the samples of a draw that passed every per-fragment test (scissor, sample
 *          mask, stencil and depth among them), and pipeline statistics queries, which count what each stage of the
 *          pipeline did; a pool of either kind, its results read without waiting, and occlusion culling's decision
 *          from them.
 * @details Design discussion: lessons/81-occlusion-and-pipeline-statistics-queries.html
 *
 *          A query is begun and ended around commands in a command buffer; while it is active it counts. An occlusion
 *          query gives one number, the samples that passed; a statistics query one number for each statistic asked
 *          for, written in the order of their bits. Both are reset before they are begun, as Lesson 80's timestamps
 *          are, and read once the commands have run.
 */
#pragma once

#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Resources
{
class Buffer;
} // namespace FRG::Resources

namespace FRG::Profiling
{


/// @brief How many statistics @p flags asks for: the values a statistics query writes for one query.
[[nodiscard]] uint32_t StatisticsCount(VkQueryPipelineStatisticFlags flags) noexcept;

/**
 * @brief   Where @p statistic's value is among a query's values for @p flags: the number of bits of @p flags below it.
 *          nullopt when @p flags does not ask for it.
 */
[[nodiscard]] std::optional<uint32_t> StatisticIndex(VkQueryPipelineStatisticFlags flags,
                                                     VkQueryPipelineStatisticFlagBits statistic) noexcept;

/// @brief A statistic's name, as a profiler shows it ("fragment shader invocations"); "unknown" for any other value.
[[nodiscard]] const char* StatisticName(VkQueryPipelineStatisticFlagBits statistic) noexcept;

/**
 * @brief   A pool of occlusion or pipeline statistics queries.
 */
class QueryPool final
{
public:
    /**
     * @brief   A pool of @p count occlusion queries.
     * @return  InvalidArgument for 0 queries; VulkanCallFailed with vkCreateQueryPool's VkResult.
     */
    [[nodiscard]] static Core::Result<QueryPool> CreateOcclusion(const Devices::Device& device, uint32_t count);

    /**
     * @brief   A pool of @p count pipeline statistics queries, each counting the statistics of @p statistics. The device
     *          must have been made with the pipelineStatisticsQuery feature (VUID-VkQueryPoolCreateInfo-queryType-00791).
     *          That is the caller's to do. An app asks for it in the DeviceFeatureSet it gives App::CreateDevice,
     *          `.Require(&VkPhysicalDeviceFeatures::pipelineStatisticsQuery)` (and occlusionQueryPrecise for Begin's
     *          @p precise); a program that makes its own device gives DeviceBuilder::AddExtensionStruct a
     *          VkPhysicalDeviceFeatures2 with the feature set. This function can only ask whether the GPU has the
     *          feature, not whether the device was made with it.
     * @return  InvalidArgument for 0 queries or no statistics; FeatureUnsupported when the GPU does not have the
     *          feature; VulkanCallFailed with vkCreateQueryPool's VkResult.
     */
    [[nodiscard]] static Core::Result<QueryPool> CreateStatistics(const Devices::Device& device, uint32_t count,
                                                            VkQueryPipelineStatisticFlags statistics);

    ~QueryPool() = default;
    QueryPool(const QueryPool&)            = delete;
    QueryPool& operator=(const QueryPool&) = delete;
    QueryPool(QueryPool&&) noexcept        = default;
    QueryPool& operator=(QueryPool&&) noexcept = default;

    [[nodiscard]] VkQueryPool Handle() const noexcept;
    [[nodiscard]] uint32_t Count() const noexcept;
    /// @brief The values one query writes: 1 for occlusion, StatisticsCount of the statistics for statistics.
    [[nodiscard]] uint32_t ValuesPerQuery() const noexcept;

    /// @brief Records the reset of every query, before any of them is begun.
    void Reset(VkCommandBuffer cmd) const;
    /// @brief Records the start of query @p query; @p precise asks an occlusion query for the exact count (the
    ///        occlusionQueryPrecise feature). A query past the last: FRG_ASSERT, and nothing is recorded. @p precise
    ///        on a statistics pool, which must not have the flag (VUID-vkCmdBeginQuery-queryType-00800): FRG_ASSERT,
    ///        and the query is begun without it.
    void Begin(VkCommandBuffer cmd, uint32_t query, bool precise = false) const;
    /// @brief Records the end of query @p query. A query past the last: FRG_ASSERT, and nothing is recorded.
    void End(VkCommandBuffer cmd, uint32_t query) const;

    /**
     * @brief   Each query's values, or nullopt for a query that is not available: not ended, or not yet run. Read with
     *          64-bit values and VK_QUERY_RESULT_WITH_AVAILABILITY_BIT, without VK_QUERY_RESULT_WAIT_BIT.
     * @return  VulkanCallFailed with vkGetQueryPoolResults' VkResult when it is an error (VK_NOT_READY is not one).
     */
    [[nodiscard]] Core::Result<std::vector<std::optional<std::vector<uint64_t>>>> Read() const;

    /// @brief RecordCopyResults' count that means every query from the first one given to the pool's last.
    static constexpr uint32_t kToTheLast = UINT32_MAX;

    /// @brief The bytes one query takes where Read reads it and where RecordCopyResults copies it: ValuesPerQuery()
    ///        values and then its availability, each a 64-bit word, so (ValuesPerQuery() + 1) * 8.
    [[nodiscard]] VkDeviceSize ResultStride() const noexcept;

    /**
     * @brief   Records the copy, on the GPU, of @p count queries from @p firstQuery into @p buffer from byte @p offset,
     *          laid out as Read reads them: query after query in the pool's order, each its ValuesPerQuery() values and
     *          then its availability, 64-bit words, ResultStride() bytes a query. A @p count of kToTheLast copies every
     *          query from @p firstQuery to the last.
     * @details The copy waits on the GPU for each query's answer (VK_QUERY_RESULT_WAIT_BIT), so each copied query's
     *          availability word is not 0. And, whatever the flags, Vulkan asks that each query of the range was made
     *          available by commands that run before the copy: ended earlier in this command buffer, or in one submitted
     *          before it (VUID-vkCmdCopyQueryPoolResults-None-08752). Unlike Read, the copy cannot answer "nothing" for a query
     *          never begun. It is recorded outside rendering (VUID-vkCmdCopyQueryPoolResults-renderpass).
     *
     *          What must hold. Each is reported with FRG_ASSERT, and then nothing is recorded:
     *          - the range holds at least one query and ends inside the pool
     *            (VUID-vkCmdCopyQueryPoolResults-firstQuery-09436, VUID-vkCmdCopyQueryPoolResults-firstQuery-09437);
     *          - @p offset is a multiple of 8, as 64-bit values need (VUID-vkCmdCopyQueryPoolResults-flags-00823);
     *          - the words fit in @p buffer from @p offset (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824);
     *          - @p buffer was made with VK_BUFFER_USAGE_TRANSFER_DST_BIT (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825).
     *
     *          The copy is a write at VK_PIPELINE_STAGE_2_COPY_BIT with VK_ACCESS_2_TRANSFER_WRITE_BIT. Whatever reads
     *          the words next needs a barrier from that write first: Sync::RecordBufferBarrier of the same bytes for a
     *          shader or an indirect draw, Resources::RecordHostReadBarrier for the CPU.
     */
    void RecordCopyResults(VkCommandBuffer cmd, const Resources::Buffer& buffer, VkDeviceSize offset,
                           uint32_t firstQuery = 0u, uint32_t count = kToTheLast) const;

private:
    QueryPool() = default;

    struct PoolDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkQueryPool handle) const noexcept;
    };

    Core::UniqueHandle<VkQueryPool, PoolDeleter> pool_;
    VkDevice    device_{VK_NULL_HANDLE};
    VkQueryType type_{VK_QUERY_TYPE_OCCLUSION};
    uint32_t    count_{0u};
    uint32_t    values_{1u};
};

/**
 * @brief   Occlusion culling's decision from a query of last frame's draw: draw it unless its query came back with fewer
 *          than @p threshold samples. A query not yet available (nullopt) counts as visible: an object is never left
 *          out for lack of an answer. A threshold above 1 needs a query begun with PRECISE: without it, a count only
 *          tells zero from not zero ("an implementation may generate any non-zero result value for the query if the
 *          count of passing samples is non-zero").
 */
[[nodiscard]] bool IsVisible(const std::optional<uint64_t>& samples, uint64_t threshold = 1u) noexcept;

} // namespace FRG::Profiling