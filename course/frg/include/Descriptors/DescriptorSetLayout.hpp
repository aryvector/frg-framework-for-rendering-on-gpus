/**
 * @file    DescriptorSetLayout.hpp
 * @brief   Describing what resources a shader expects, and binding them.
 * @details Design discussion: lessons/30-descriptors.html (set layouts, pools, sets),
 *          lessons/31-descriptor-writes.html (ValidateDescriptorWrites, PlannedWrite, DescriptorWriter)
 */
#pragma once

#include <Core/Log.hpp>

#include <Core/Result.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>
#include <string>
#include <map>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Shaders
{
struct ReflectionResult;
} // namespace FRG::Shaders

namespace FRG::Descriptors
{


/// One binding of a descriptor set layout.
struct DescriptorBinding final
{
    uint32_t                 binding{0u};
    VkDescriptorType         type{VK_DESCRIPTOR_TYPE_MAX_ENUM};
    uint32_t                 count{1u};
    VkShaderStageFlags       stages{0u};
    /// UPDATE_AFTER_BIND, PARTIALLY_BOUND, VARIABLE_DESCRIPTOR_COUNT — what bindless tables need.
    VkDescriptorBindingFlags flags{0u};
    /// Samplers baked into the layout: as many as count, for SAMPLER or COMBINED_IMAGE_SAMPLER bindings.
    std::vector<VkSampler>   immutableSamplers{};
};

/// How many descriptors of one type are needed.
struct PoolRequirement final
{
    VkDescriptorType type{VK_DESCRIPTOR_TYPE_MAX_ENUM};
    uint32_t         count{0u};
};

/**
 * @brief   Totals the descriptors needed to allocate @p setCount sets of a layout.
 * @details Pure arithmetic over the layout's bindings, so the sizing rule can
 *          be tested without a device. Undersizing a pool may fail at allocation
 *          time, usually during a level load, which is a bad moment to find out;
 *          lavapipe does not fail it at all (Lesson 30, Step 5).
 *
 * @par What must hold
 * One requirement per descriptor type, its count the sum, over the bindings of that type, of each binding's descriptor
 * count times @p setCount: a pool wants one entry per type, not one per binding. A type whose total is 0 (no
 * descriptors, or a @p setCount of 0) has no entry: Vulkan allows no pool size of 0
 * (VUID-VkDescriptorPoolSize-descriptorCount-00302).
 */
[[nodiscard]] std::vector<PoolRequirement>
    ComputePoolRequirements(const std::vector<DescriptorBinding>& bindings,
                            uint32_t setCount);

/// Everything a descriptor set layout is made of.
struct DescriptorSetLayoutDesc final
{
    std::vector<DescriptorBinding>   bindings;
    VkDescriptorSetLayoutCreateFlags flags{0u};        ///< UPDATE_AFTER_BIND_POOL, PUSH_DESCRIPTOR, ...
    std::vector<void*>               extensionStructs; ///< extend VkDescriptorSetLayoutCreateInfo
    std::string                      debugName;
};

/// The pointer-linked structures one vkCreateDescriptorSetLayout reads. Not copyable or movable.
class DescriptorSetLayoutAssembly final
{
public:
    DescriptorSetLayoutAssembly() = default;
    DescriptorSetLayoutAssembly(const DescriptorSetLayoutAssembly&) = delete;
    DescriptorSetLayoutAssembly& operator=(const DescriptorSetLayoutAssembly&) = delete;
    DescriptorSetLayoutAssembly(DescriptorSetLayoutAssembly&&) = delete;
    DescriptorSetLayoutAssembly& operator=(DescriptorSetLayoutAssembly&&) = delete;

    VkDescriptorSetLayoutCreateInfo             info{};
    std::vector<VkDescriptorSetLayoutBinding>   bindings;
    std::vector<VkDescriptorBindingFlags>       bindingFlags;
    VkDescriptorSetLayoutBindingFlagsCreateInfo flagsInfo{};
};

/**
 * @brief   Fills @p out with the create-info @p desc describes: one VkDescriptorSetLayoutBinding per
 *          binding, pointing at its immutable samplers; if any binding has flags, a
 *          VkDescriptorSetLayoutBindingFlagsCreateInfo with one entry per binding chained first, your
 *          structures after it. @p out points into @p desc: keep it alive.
 */
void AssembleDescriptorSetLayout(const DescriptorSetLayoutDesc& desc, DescriptorSetLayoutAssembly& out);

/**
 * @brief   One message per rule broken: a binding number used twice; immutable samplers that are not one
 *          per descriptor, or on a type that takes no sampler; VARIABLE_DESCRIPTOR_COUNT on any binding but
 *          the highest-numbered; UPDATE_AFTER_BIND on a binding of a layout without UPDATE_AFTER_BIND_POOL.
 */
[[nodiscard]] std::vector<std::string> ValidateDescriptorSetLayout(const DescriptorSetLayoutDesc& desc);

/**
 * @brief   Declares a descriptor set layout binding by binding. The Set functions change the binding added
 *          last. Build validates, then creates; it logs a failure, once.
 */
class DescriptorSetLayoutBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "DescriptorSetLayout".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"DescriptorSetLayout"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    DescriptorSetLayoutBuilder& AddBinding(uint32_t binding, VkDescriptorType type, VkShaderStageFlags stages, uint32_t count = 1u);
    DescriptorSetLayoutBuilder& AddFromReflection(const Shaders::ReflectionResult& reflection, uint32_t set);
    DescriptorSetLayoutBuilder& SetBindingFlags(VkDescriptorBindingFlags flags);          ///< of the binding added last
    DescriptorSetLayoutBuilder& SetImmutableSamplers(std::vector<VkSampler> samplers);    ///< of the binding added last
    DescriptorSetLayoutBuilder& AddFlags(VkDescriptorSetLayoutCreateFlags flags);
    DescriptorSetLayoutBuilder& AddExtensionStruct(void* structure);
    DescriptorSetLayoutBuilder& SetDebugName(std::string name);

    [[nodiscard]] const DescriptorSetLayoutDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] DescriptorSetLayoutDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] std::vector<std::string> Validate() const { return ValidateDescriptorSetLayout(desc_); }
    [[nodiscard]] Core::Result<class DescriptorSetLayout> Build(const Devices::Device& device) const;

private:
    DescriptorBinding* Last(std::string_view what);
    DescriptorSetLayoutDesc desc_;
};

class DescriptorSetLayout final
{
public:
    DescriptorSetLayout() = default;
    ~DescriptorSetLayout() = default;
    DescriptorSetLayout(const DescriptorSetLayout&)            = delete;
    DescriptorSetLayout& operator=(const DescriptorSetLayout&) = delete;
    DescriptorSetLayout(DescriptorSetLayout&&) noexcept        = default;
    DescriptorSetLayout& operator=(DescriptorSetLayout&&) noexcept = default;

    [[nodiscard]] VkDescriptorSetLayout Handle() const noexcept;
    [[nodiscard]] const std::vector<DescriptorBinding>& Bindings() const noexcept;

private:
    friend class DescriptorSetLayoutBuilder;

    struct LayoutDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkDescriptorSetLayout handle) const noexcept;
    };

    Core::UniqueHandle<VkDescriptorSetLayout, LayoutDeleter> layout_;
    std::vector<DescriptorBinding> bindings_;
};
/// How the allocator sizes each pool it creates.
struct DescriptorPoolDesc final
{
    uint32_t                     setsPerPool{256u};
    /// Descriptors of each type to allow per set; multiplied by setsPerPool for each pool.
    std::vector<PoolRequirement> perSet{{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u},
                                        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u}, {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u}};
    VkDescriptorPoolCreateFlags  flags{0u};          ///< UPDATE_AFTER_BIND for bindless sets, say
    std::vector<void*>           extensionStructs;   ///< extend VkDescriptorPoolCreateInfo
};

/// @brief   The pool sizes one pool gets: each per-set count times setsPerPool, one entry per type.
[[nodiscard]] std::vector<VkDescriptorPoolSize> MakeDescriptorPoolSizes(const DescriptorPoolDesc& desc);

class DescriptorAllocator final
{
public:
    /**
     * @brief   An allocator that creates pools as @p desc says, a new one whenever the current one is full.
     * @return  InvalidArgument for a @p desc with setsPerPool 0: such a pool would hold nothing.
     * @par What to log
     * Debug for each new pool: "Descriptor pool 3 created: 256 sets". Failure: once.
     */
    [[nodiscard]] static Core::Result<DescriptorAllocator> Create(const Devices::Device& device, const DescriptorPoolDesc& desc = {});
    ~DescriptorAllocator() = default;
    DescriptorAllocator(const DescriptorAllocator&)            = delete;
    DescriptorAllocator& operator=(const DescriptorAllocator&) = delete;
    DescriptorAllocator(DescriptorAllocator&&) noexcept        = default;
    DescriptorAllocator& operator=(DescriptorAllocator&&) noexcept = default;

    [[nodiscard]] Core::Result<VkDescriptorSet> Allocate(const DescriptorSetLayout& layout);
    /// For a layout whose last binding has VARIABLE_DESCRIPTOR_COUNT: @p count descriptors in it,
    /// through VkDescriptorSetVariableDescriptorCountAllocateInfo.
    [[nodiscard]] Core::Result<VkDescriptorSet> Allocate(const DescriptorSetLayout& layout, uint32_t variableCount);
    void ResetPools();
    /// How many pools exist - for tuning setsPerPool, and for tests.
    [[nodiscard]] size_t PoolCount() const noexcept { return pools_.size(); }

private:
    DescriptorAllocator() = default;
    struct PoolDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkDescriptorPool handle) const noexcept;
    };
    const Devices::Device*      device_{nullptr};
    DescriptorPoolDesc desc_;
    std::vector<Core::UniqueHandle<VkDescriptorPool, PoolDeleter>> pools_;
    size_t currentPool_{0u};
    /// What each pool has handed out, counted here: a driver need not refuse a set past a pool's budget - measured,
    /// lavapipe enforces neither maxSets nor the descriptor counts - so the allocator opens a new pool by its own count,
    /// the same on every driver; an error the driver still returns (out of memory, say) is passed on (Lesson 30, Step 5).
    std::vector<uint32_t> setsInPool_;
    std::vector<std::map<VkDescriptorType, uint32_t>> usedInPool_;
};

/// @brief   Declares how descriptor pools are sized. Build calls DescriptorAllocator::Create.
class DescriptorAllocatorBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "DescriptorAllocator".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"DescriptorAllocator"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    DescriptorAllocatorBuilder& SetSetsPerPool(uint32_t sets);                          ///< 0 is a bug
    /// Replaces the default per-set counts with exactly the ones set this way, in order.
    DescriptorAllocatorBuilder& SetDescriptorsPerSet(VkDescriptorType type, uint32_t count);
    DescriptorAllocatorBuilder& AddFlags(VkDescriptorPoolCreateFlags flags);
    DescriptorAllocatorBuilder& AddExtensionStruct(void* structure);

    [[nodiscard]] const DescriptorPoolDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] DescriptorPoolDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] Core::Result<DescriptorAllocator> Build(const Devices::Device& device) const;

private:
    DescriptorPoolDesc desc_;
    bool               replacedDefaults_{false};
};

struct PlannedWrite final
{
    uint32_t         binding{0u};
    VkDescriptorType type{VK_DESCRIPTOR_TYPE_MAX_ENUM};
    uint32_t         count{1u};   ///< Elements written into an array binding.
    uint32_t         arrayElement{0u};
};

/**
 * @brief   Checks the writes of a set's first, complete fill against the bindings of its set layout.
 * @return  One message per problem, naming the binding, and the VUID where the message is a Vulkan rule (a write past
 *          the binding that Vulkan would carry into the bindings after it, and an element written twice, are the
 *          engine's own rules); empty means the writes agree with the set layout.
 *
 * @details vkUpdateDescriptorSets returns nothing: Vulkan reports these, if at all, only through the validation layer,
 *          at vkUpdateDescriptorSets. Lesson 31 measured layer 1.4.357 reporting a write to a skipped binding (00316)
 *          and one into a set layout of no bindings (10009); without the layer, this check is the only report (and
 *          lavapipe on Windows crashed on the second in 19 of 20 runs). The check is pure comparison, so it can run, and be tested,
 *          without a GPU. It judges the writes as the whole of what a new set is given: a later update of a few
 *          bindings would be reported for the bindings it leaves out.
 *
 * @par What to check
 * Every write names a binding the set layout declares with at least one descriptor, and writes at least one. Its
 * descriptor type is that binding's, and it is not a write of type SAMPLER to a binding with immutable samplers,
 * which no write may replace (VUID 02752). Its array element plus count stays within the binding's count: the
 * engine writes one binding per write, where Vulkan would carry the rest into the bindings after it (VUID 00321 when
 * they cannot hold it). No element of a
 * binding is written by two writes; two writes to different elements of one array are fine (a bindless table is
 * written a slot at a time). And every
 * element of every binding with descriptors is written, except in a PARTIALLY_BOUND binding and a SAMPLER one with
 * immutable samplers: a dispatch or draw whose shader uses a descriptor never written is invalid Vulkan (Lesson 30,
 * Step 4), and a shader that uses an array uses every element of it. A binding no write reached is "never written";
 * one with some elements left out says how many, and the first.
 */
[[nodiscard]] std::vector<std::string>
    ValidateDescriptorWrites(const std::vector<DescriptorBinding>& layout,
                             const std::vector<PlannedWrite>& writes);

/**
 * @brief   Collects descriptor writes, then applies them to a set in one vkUpdateDescriptorSets.
 * @details Every write names a binding and the array element it starts at, so one binding of a bindless
 *          array can be written a slot at a time. MakeWrites produces the VkWriteDescriptorSet list —
 *          pointing into this writer's own storage — and is deleted on a temporary writer, where those
 *          pointers would dangle before the list was used. That catches only a direct call on a temporary:
 *          DescriptorWriter().WriteImage(...).MakeWrites(set) compiles, because WriteImage returns a reference, and
 *          its list dangles at the end of the line. Keep the writer in a variable, or end a chain with Update.
 *          Each MakeWrites call rebuilds the structures the acceleration-structure writes point at, so only the list
 *          from the latest call is valid.
 */
class DescriptorWriter final
{
public:
    DescriptorWriter() = default;
    DescriptorWriter& WriteImage(uint32_t binding, VkImageView view, VkSampler sampler, VkImageLayout layout,
                                 VkDescriptorType type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, uint32_t arrayElement = 0u);
    DescriptorWriter& WriteImages(uint32_t binding, std::span<const VkDescriptorImageInfo> images,
                                  VkDescriptorType type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, uint32_t firstElement = 0u);
    DescriptorWriter& WriteBuffer(uint32_t binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range,
                                  VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, uint32_t arrayElement = 0u);
    /// several buffers into an array binding, from firstElement on, in one write
    DescriptorWriter& WriteBuffers(uint32_t binding, std::span<const VkDescriptorBufferInfo> buffers,
                                   VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, uint32_t firstElement = 0u);
    /// a buffer view, for a uniform or storage texel buffer binding
    DescriptorWriter& WriteTexelBuffer(uint32_t binding, VkBufferView view,
                                       VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, uint32_t arrayElement = 0u);
    DescriptorWriter& WriteAccelerationStructure(uint32_t binding, VkAccelerationStructureKHR structure, uint32_t arrayElement = 0u);

    /// @brief   The writes, for @p set, as Vulkan reads them — acceleration structures through a chained
    ///          VkWriteDescriptorSetAccelerationStructureKHR each. Valid while this writer is alive and unchanged,
    ///          and until the next MakeWrites call.
    [[nodiscard]] std::vector<VkWriteDescriptorSet> MakeWrites(VkDescriptorSet set) const &;
    std::vector<VkWriteDescriptorSet> MakeWrites(VkDescriptorSet set) const && = delete;
    /// @brief   The writes as ValidateDescriptorWrites checks them.
    [[nodiscard]] std::vector<PlannedWrite> Planned() const;

    void Update(const Devices::Device& device, VkDescriptorSet set);   ///< vkUpdateDescriptorSets(MakeWrites(set))
    DescriptorWriter& Reset() noexcept;

private:
    enum class Kind : uint8_t { Image, Buffer, TexelBuffer, AccelerationStructure };
    struct PendingWrite final
    {
        uint32_t         binding{0u};
        VkDescriptorType type{VK_DESCRIPTOR_TYPE_MAX_ENUM};
        uint32_t         arrayElement{0u};
        uint32_t         count{1u};
        Kind             kind{Kind::Image};
        size_t           first{0u};          ///< index of its first entry in the matching storage
    };
    std::vector<VkDescriptorImageInfo>      imageInfos_;
    std::vector<VkDescriptorBufferInfo>     bufferInfos_;
    std::vector<VkBufferView>               texelViews_;
    std::vector<VkAccelerationStructureKHR> structures_;
    mutable std::vector<VkWriteDescriptorSetAccelerationStructureKHR> structureWrites_;
    std::vector<PendingWrite>               writes_;
};

} // namespace FRG::Descriptors