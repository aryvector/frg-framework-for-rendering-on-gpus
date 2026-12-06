// Fixit 53a's subject, Lesson 53's ImageStats as it should be. MyTests.cpp must pass on this. A planted bug includes it with one of
// the three shaders replaced (FRG_STATS_TONEMAP, FRG_STATS_MEAN or FRG_STATS_HISTOGRAM defined before it).
#include "ImageStats.hpp"
#include "ImageStatsSpirv.hpp"

#include <cstring>
#include <string>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

#ifndef FRG_STATS_TONEMAP
#define FRG_STATS_TONEMAP ::FRG::Stats::k_tonemap_comp
#endif
#ifndef FRG_STATS_MEAN
#define FRG_STATS_MEAN ::FRG::Stats::k_mean_comp
#endif
#ifndef FRG_STATS_HISTOGRAM
#define FRG_STATS_HISTOGRAM ::FRG::Stats::k_histogram_comp
#endif

namespace Subject
{
namespace
{
// One dispatch of @p spirv: binding 0 holds @p in, binding 1 @p outWords words (zeroed first), push constants
// {exposure, count}; the words that come back.
Result<std::vector<uint32_t>> Dispatch(FRG::Test::Kit& kit, std::span<const uint32_t> spirv, std::span<const std::byte> in, size_t outWords,
                                       float exposure, uint32_t count, uint32_t groups)
{
    const VkDevice d = kit.gpu.device.Handle();
    Buffer a = FRG::Test::MakeBuffer(kit, std::max<VkDeviceSize>(in.size(), 4u), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
    Buffer b = FRG::Test::MakeBuffer(kit, outWords * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    std::memcpy(a.MappedData(), in.data(), in.size());
    std::memset(b.MappedData(), 0, outWords * 4u);
    // HostCached memory is coherent on the course's GPU, but on a GPU whose cached memory is not, the CPU's writes
    // must be flushed to the GPU, and its cache invalidated before reading what the GPU wrote (Lesson 16).
    if (Result<void> flushed = b.Flush(); !flushed) return flushed.GetError();
    VkDescriptorSetLayoutBinding bind[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                            {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 2u;
    li.pBindings = bind;
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    if (VkResult r = vkCreateDescriptorSetLayout(d, &li, nullptr, &setLayout); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreateDescriptorSetLayout", r);
    VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    pli.pushConstantRangeCount = 1u;
    pli.pPushConstantRanges = &range;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    vkCreatePipelineLayout(d, &pli, nullptr, &layout);
    VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    mi.codeSize = spirv.size() * 4u;
    mi.pCode = spirv.data();
    VkShaderModule module = VK_NULL_HANDLE;
    vkCreateShaderModule(d, &mi, nullptr, &module);
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    ci.layout = layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult made = vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
    vkDestroyShaderModule(d, module, nullptr);
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 1u;
    dpi.pPoolSizes = &ps;
    VkDescriptorPool pool = VK_NULL_HANDLE;
    vkCreateDescriptorPool(d, &dpi, nullptr, &pool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = pool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set = VK_NULL_HANDLE;
    vkAllocateDescriptorSets(d, &dai, &set);
    VkDescriptorBufferInfo infos[2] = {{a.Handle(), 0u, VK_WHOLE_SIZE}, {b.Handle(), 0u, VK_WHOLE_SIZE}};
    VkWriteDescriptorSet w[2]{};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[k].dstSet = set;
        w[k].dstBinding = k;
        w[k].descriptorCount = 1u;
        w[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w[k].pBufferInfo = &infos[k];
    }
    vkUpdateDescriptorSets(d, 2u, w, 0u, nullptr);
    Result<void> ran = made != VK_SUCCESS ? Result<void>(Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", made))
                                          : ImmediateSubmit(kit.gpu.device, *kit.pool, [&](VkCommandBuffer cb) {
                                                vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
                                                vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
                                                const struct { float exposure; uint32_t count; } push{exposure, count};
                                                vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, &push);
                                                vkCmdDispatch(cb, groups, 1u, 1u);
                                                VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT,
                                                                   VK_ACCESS_HOST_READ_BIT};
                                                vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb,
                                                                     0u, nullptr, 0u, nullptr);
                                            });
    vkDestroyDescriptorPool(d, pool, nullptr);
    vkDestroyPipeline(d, pipeline, nullptr);
    vkDestroyPipelineLayout(d, layout, nullptr);
    vkDestroyDescriptorSetLayout(d, setLayout, nullptr);
    if (!ran) return ran.GetError();
    if (Result<void> seen = b.Invalidate(); !seen) return seen.GetError();
    std::vector<uint32_t> out(outWords);
    std::memcpy(out.data(), b.MappedData(), outWords * 4u);
    return out;
}

uint32_t Groups(size_t count) { return static_cast<uint32_t>((count + 63u) / 64u); }
} // namespace

Result<std::vector<uint8_t>> TonemapToUnorm8(FRG::Test::Kit& kit, std::span<const float> values, float exposure)
{
    if (values.empty()) return std::vector<uint8_t>{};
    Result<std::vector<uint32_t>> words = Dispatch(kit, FRG_STATS_TONEMAP, std::as_bytes(values), values.size(), exposure,
                                                   static_cast<uint32_t>(values.size()), Groups(values.size()));
    if (!words) return words.GetError();
    return std::vector<uint8_t>(words->begin(), words->end());   // each word holds its code in the low 8 bits
}

Result<float> MeanOnGpu(FRG::Test::Kit& kit, std::span<const float> values)
{
    if (values.empty()) return Error(ErrorCode::InvalidArgument, "the mean of no values");
    Result<std::vector<uint32_t>> words = Dispatch(kit, FRG_STATS_MEAN, std::as_bytes(values), 1u, 1.0f, static_cast<uint32_t>(values.size()), 1u);
    if (!words) return words.GetError();
    float mean = 0.0f;
    std::memcpy(&mean, words->data(), 4u);
    return mean;
}

Result<std::array<uint32_t, 256>> HistogramOnGpu(FRG::Test::Kit& kit, std::span<const uint8_t> codes)
{
    std::array<uint32_t, 256> bins{};
    if (codes.empty()) return bins;
    const std::vector<uint32_t> wide(codes.begin(), codes.end());   // one code per word, as the shader reads them
    Result<std::vector<uint32_t>> words = Dispatch(kit, FRG_STATS_HISTOGRAM, std::as_bytes(std::span(wide)), 256u, 1.0f,
                                                   static_cast<uint32_t>(codes.size()), Groups(codes.size()));
    if (!words) return words.GetError();
    std::copy(words->begin(), words->end(), bins.begin());
    return bins;
}

} // namespace Subject
