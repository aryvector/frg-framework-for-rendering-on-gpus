/**
 * @file    PrefixSum.hpp
 * @brief   Lesson 72's subject: the running totals of a list of numbers, worked out on the GPU in two passes. You write
 *          its tests, in MyTests.cpp; you do not change it.
 * @details The sum at i is values[0] + ... + values[i], in 32-bit unsigned arithmetic (it wraps past 2^32 - 1, as
 *          uint32_t does on the CPU). Two compute shaders (the GLSL is in PrefixSumSpirv.hpp, above its SPIR-V):
 *            * pass 1, scan.comp: each group of 64 sums its own values in shared memory, writes them to the output,
 *              and writes its group's total to a buffer of totals, one a group;
 *            * pass 2, add.comp: each group adds the totals of the groups before it to its 64 sums.
 *          Record puts both passes in a command buffer with the barriers they need: pass 2 reads what pass 1 wrote,
 *          so a barrier from the compute stage's writes to its reads and writes comes between them; after pass 2, a
 *          barrier from its writes to the compute stage's reads and writes and to the host's reads, so the host can
 *          read the sums after the fence, and a second recording in the same command buffer comes after the first.
 *          The three buffers are made when the PrefixSum is, filled with 0, and used again by every run.
 */
#pragma once

#include "GpuKit.hpp"
#include <Resources/Buffer.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace Subject
{

class PrefixSum final
{
public:
    /// @brief   The pipelines and buffers for running totals of up to @p capacity values (at least 1), on @p kit's device.
    [[nodiscard]] static FRG::Core::Result<PrefixSum> Create(FRG::Test::Kit& kit, uint32_t capacity);

    /// @brief   Copies @p values (at most the capacity) into the input buffer, from the host. Not while a run that uses
    ///          the buffer is on the GPU.
    void Write(std::span<const uint32_t> values);

    /// @brief   Records into @p cb both passes over the first @p count values of the input, and their barriers. It can be
    ///          recorded more than once into one command buffer.
    /// @return  InvalidArgument for a count of 0 or above the capacity, and nothing is recorded.
    [[nodiscard]] FRG::Core::Result<void> Record(VkCommandBuffer cb, uint32_t count) const;

    /// @brief   The first @p count sums, read by the host. Call it after the fence of the submission Record was in.
    [[nodiscard]] std::vector<uint32_t> Read(uint32_t count) const;

    /// @brief   Write, then Record in one ImmediateSubmit, then Read: the running totals of @p values.
    /// @return  The sums; none for no values; InvalidArgument for more than the capacity.
    [[nodiscard]] FRG::Core::Result<std::vector<uint32_t>> Run(std::span<const uint32_t> values);

    [[nodiscard]] uint32_t Capacity() const noexcept { return capacity_; }

    PrefixSum(PrefixSum&& other) noexcept;
    PrefixSum& operator=(PrefixSum&&) = delete;
    PrefixSum(const PrefixSum&) = delete;
    PrefixSum& operator=(const PrefixSum&) = delete;
    ~PrefixSum();

private:
    PrefixSum() = default;

    FRG::Test::Kit*            kit_{nullptr};
    uint32_t              capacity_{0u};
    std::optional<FRG::Resources::Buffer> in_, out_, totals_;
    VkDescriptorSetLayout setLayout_{VK_NULL_HANDLE};
    VkPipelineLayout      layout_{VK_NULL_HANDLE};
    VkDescriptorPool      pool_{VK_NULL_HANDLE};
    VkDescriptorSet       set_{VK_NULL_HANDLE};
    VkPipeline            scan_{VK_NULL_HANDLE};
    VkPipeline            add_{VK_NULL_HANDLE};
};

} // namespace Subject
