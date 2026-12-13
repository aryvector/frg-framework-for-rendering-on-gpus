// For traces.cpp only (renders/.noship): subject/PrefixSum.hpp's class, copied as it is (lines below), with no
// #pragma once, so that traces.cpp can declare it again inside each planted bug's namespace (Bug01 to Bug11) and compile
// that bug's PrefixSum.cpp beside the correct one. Copy it again if the subject's header changes.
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
