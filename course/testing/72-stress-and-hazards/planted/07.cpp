// Lesson 72's planted bug 07. Read it after the judge has named it, not before: your tests are meant to find it.
// It keeps the larger of the old and the new value at each place of the input, rather than writing over it.
#include "PrefixSum.hpp"
#include "PrefixSumSpirv.hpp"

#include <Commands/Command.hpp>

#include <algorithm>
#include <cstring>
#include <string>
#include <utility>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

#ifndef FRG_PREFIX_SCAN
#define FRG_PREFIX_SCAN ::FRG::Prefix::k_scan_comp
#endif

namespace Subject
{
namespace
{
constexpr uint32_t kGroup = 64u;   // both shaders' local_size_x

uint32_t GroupsFor(uint32_t count) { return (count + kGroup - 1u) / kGroup; }

void RecordBarrier(VkCommandBuffer cb, VkPipelineStageFlags srcStage, VkAccessFlags srcAccess, VkPipelineStageFlags dstStage,
                   VkAccessFlags dstAccess)
{
    VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, srcAccess, dstAccess};
    vkCmdPipelineBarrier(cb, srcStage, dstStage, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
}

Result<VkPipeline> MakePipeline(VkDevice d, VkPipelineLayout layout, std::span<const uint32_t> spirv)
{
    VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    mi.codeSize = spirv.size() * 4u;
    mi.pCode = spirv.data();
    VkShaderModule module = VK_NULL_HANDLE;
    if (VkResult r = vkCreateShaderModule(d, &mi, nullptr, &module); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreateShaderModule", r);
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    ci.layout = layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult made = vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
    vkDestroyShaderModule(d, module, nullptr);
    if (made != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", made);
    return pipeline;
}
} // namespace

Result<PrefixSum> PrefixSum::Create(FRG::Test::Kit& kit, uint32_t capacity)
{
    if (capacity == 0u) return Error(ErrorCode::InvalidArgument, "a PrefixSum of no values");
    const VkDevice d = kit.gpu.device.Handle();
    PrefixSum p;
    p.kit_ = &kit;
    p.capacity_ = capacity;
    p.in_.emplace(FRG::Test::MakeBuffer(kit, capacity * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible));
    p.out_.emplace(FRG::Test::MakeBuffer(kit, capacity * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached));
    p.totals_.emplace(FRG::Test::MakeBuffer(kit, GroupsFor(capacity) * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible));
    for (const std::optional<Buffer>* b : {&p.in_, &p.out_, &p.totals_}) std::memset((*b)->MappedData(), 0, (*b)->Size());
    VkDescriptorSetLayoutBinding bind[3]{};
    for (uint32_t k = 0; k < 3u; ++k) bind[k] = {k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 3u;
    li.pBindings = bind;
    if (VkResult r = vkCreateDescriptorSetLayout(d, &li, nullptr, &p.setLayout_); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreateDescriptorSetLayout", r);
    VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &p.setLayout_;
    pli.pushConstantRangeCount = 1u;
    pli.pPushConstantRanges = &range;
    if (VkResult r = vkCreatePipelineLayout(d, &pli, nullptr, &p.layout_); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r);
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3u};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 1u;
    dpi.pPoolSizes = &ps;
    if (VkResult r = vkCreateDescriptorPool(d, &dpi, nullptr, &p.pool_); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreateDescriptorPool", r);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = p.pool_;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &p.setLayout_;
    if (VkResult r = vkAllocateDescriptorSets(d, &dai, &p.set_); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkAllocateDescriptorSets", r);
    const VkDescriptorBufferInfo infos[3] = {{p.in_->Handle(), 0u, VK_WHOLE_SIZE},
                                             {p.out_->Handle(), 0u, VK_WHOLE_SIZE},
                                             {p.totals_->Handle(), 0u, VK_WHOLE_SIZE}};
    VkWriteDescriptorSet w[3]{};
    for (uint32_t k = 0; k < 3u; ++k)
    {
        w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[k].dstSet = p.set_;
        w[k].dstBinding = k;
        w[k].descriptorCount = 1u;
        w[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w[k].pBufferInfo = &infos[k];
    }
    vkUpdateDescriptorSets(d, 3u, w, 0u, nullptr);
    Result<VkPipeline> scan = MakePipeline(d, p.layout_, FRG_PREFIX_SCAN);
    if (!scan) return scan.GetError();
    p.scan_ = *scan;
    Result<VkPipeline> add = MakePipeline(d, p.layout_, ::FRG::Prefix::k_add_comp);
    if (!add) return add.GetError();
    p.add_ = *add;
    return p;
}

void PrefixSum::Write(std::span<const uint32_t> values)
{
    auto* in = static_cast<uint32_t*>(in_->MappedData());
    for (size_t i = 0; i < std::min<size_t>(values.size(), capacity_); ++i) in[i] = std::max(in[i], values[i]);
}

Result<void> PrefixSum::Record(VkCommandBuffer cb, uint32_t count) const
{
    if (count == 0u || count > capacity_)
        return Error(ErrorCode::InvalidArgument, "a count of " + std::to_string(count) + " for a capacity of " + std::to_string(capacity_));
    const uint32_t groups = GroupsFor(count);
    const VkAccessFlags readWrite = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout_, 0u, 1u, &set_, 0u, nullptr);
    vkCmdPushConstants(cb, layout_, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u, &count);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, scan_);
    vkCmdDispatch(cb, groups, 1u, 1u);
    // Pass 2 reads the totals and the sums pass 1 wrote, and writes the sums again.
    RecordBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, readWrite);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, add_);
    vkCmdDispatch(cb, groups, 1u, 1u);
    // The host reads the sums after the fence; a second recording's pass 1 writes the sums and totals again.
    RecordBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT,
                  VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_HOST_BIT, readWrite | VK_ACCESS_HOST_READ_BIT);
    return {};
}

std::vector<uint32_t> PrefixSum::Read(uint32_t count) const
{
    std::vector<uint32_t> sums(std::min(count, capacity_));
    std::memcpy(sums.data(), out_->MappedData(), sums.size() * 4u);   // coherent on the course's GPU (Lesson 16)
    return sums;
}

Result<std::vector<uint32_t>> PrefixSum::Run(std::span<const uint32_t> values)
{
    if (values.empty()) return std::vector<uint32_t>{};
    if (values.size() > capacity_)
        return Error(ErrorCode::InvalidArgument, std::to_string(values.size()) + " values for a capacity of " + std::to_string(capacity_));
    Write(values);
    const uint32_t count = static_cast<uint32_t>(values.size());
    Result<void> recorded;
    Result<void> ran = ImmediateSubmit(kit_->gpu.device, *kit_->pool, [&](VkCommandBuffer cb) { recorded = Record(cb, count); });
    if (!recorded) return recorded.GetError();
    if (!ran) return ran.GetError();
    return Read(count);
}

PrefixSum::PrefixSum(PrefixSum&& o) noexcept
    : kit_(std::exchange(o.kit_, nullptr)), capacity_(o.capacity_), in_(std::move(o.in_)), out_(std::move(o.out_)),
      totals_(std::move(o.totals_)), setLayout_(std::exchange(o.setLayout_, VK_NULL_HANDLE)),
      layout_(std::exchange(o.layout_, VK_NULL_HANDLE)), pool_(std::exchange(o.pool_, VK_NULL_HANDLE)),
      set_(std::exchange(o.set_, VK_NULL_HANDLE)), scan_(std::exchange(o.scan_, VK_NULL_HANDLE)),
      add_(std::exchange(o.add_, VK_NULL_HANDLE))
{
    o.in_.reset();
    o.out_.reset();
    o.totals_.reset();
}

PrefixSum::~PrefixSum()
{
    if (kit_ == nullptr) return;
    const VkDevice d = kit_->gpu.device.Handle();
    vkDestroyPipeline(d, add_, nullptr);
    vkDestroyPipeline(d, scan_, nullptr);
    vkDestroyDescriptorPool(d, pool_, nullptr);
    vkDestroyPipelineLayout(d, layout_, nullptr);
    vkDestroyDescriptorSetLayout(d, setLayout_, nullptr);
}

} // namespace Subject
