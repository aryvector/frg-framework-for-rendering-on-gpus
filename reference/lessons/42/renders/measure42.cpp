// Lesson 42's measurements on the course's GPU, built against the reference engine (make.py): a bindless table's set
// made with all four binding flags and with each one left out, used the ways a renderer uses it, with what the validation
// layer reports at each moment; and a descriptor rewritten while a dispatch that reads it is still pending. make.py and
// the reference engine are not in your copy; make.out is the run.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include <Descriptors/BindlessTable.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Resources/Image.hpp>
#include <Core/Log.hpp>
#include <Resources/Sampler.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Sync/Sync.hpp>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;

namespace {
std::shared_ptr<MemorySink> gSink;

// The validation messages since the last call, by VUID (or the layer's UNASSIGNED id), with the call they came from,
// each counted once; or "nothing". Only the layer's messages (the log category "Validation") are read.
// The 1.4.357 layer starts with the call ("vkEndCommandBuffer(): ...") and names the VUID only in the specification
// link at the end, on a line of its own. A message that names its call after "| " instead is read too.
// A message with neither id is shown by its first 100 characters.
std::string Messages()
{
    std::vector<std::string> seen;
    for (const auto& r : gSink->Records()) {
        if (r.category != "Validation") continue;
        const std::string& m = r.message;
        const auto v = m.find("VUID-"), u = m.find("UNASSIGNED-");
        const auto at = v != std::string::npos ? v : u;
        std::string key;
        if (at != std::string::npos) key = m.substr(at, m.find_first_of(" ])\n", at) - at);
        else {
            key = "(no id) " + m.substr(0, 100);
            for (char& ch : key) if (ch == '\n' || ch == '\r') ch = ' ';
        }
        std::string call;
        if (const auto bar = m.find("| vk"); bar != std::string::npos) call = m.substr(bar + 2, m.find("()", bar) - (bar + 2));
        else if (const auto open = m.find("(): "); open != std::string::npos) {
            size_t start = open;
            while (start > 0 && (std::isalnum(static_cast<unsigned char>(m[start - 1])) || m[start - 1] == '_')) --start;
            if (m.compare(start, 2, "vk") == 0) call = m.substr(start, open - start);
        }
        if (!call.empty()) key += " in " + call + "()";
        bool again = false;
        for (const auto& s : seen) again = again || s == key;
        if (!again) seen.push_back(key);
    }
    gSink->Clear();
    std::string out;
    for (const auto& s : seen) out += (out.empty() ? "" : "\n                  ") + s;
    return out.empty() ? "nothing" : out;
}

// A 1 x 1 texture of one colour, in SHADER_READ_ONLY_OPTIMAL.
Image Solid(FRG::Test::Kit& kit, float r, float g, float b)
{
    auto t = ImageBuilder().SetExtent(1u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                 .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(kit.gpu.device, *kit.allocator);
    REQUIRE(t);
    FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
        TransitionImage(cb, t->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue c{{r, g, b, 1.f}};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCmdClearColorImage(cb, t->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &c, 1u, &all);
        TransitionImage(cb, t->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    });
    return std::move(t).Value();
}

// The "draw": a compute shader that reads the table at the index in its push constant and writes the colour out.
constexpr const char* kReader = R"(#version 450
#extension GL_EXT_nonuniform_qualifier : require
layout(local_size_x = 1) in;
layout(set = 0, binding = 0) uniform sampler2D textures[];
layout(set = 1, binding = 0) buffer Out { vec4 colour; } outBuf;
layout(push_constant) uniform PC { uint index; } pc;
void main() { outBuf.colour = texture(textures[nonuniformEXT(pc.index)], vec2(0.5)); }
)";

struct Reader {
    VkDevice device;
    VkPipelineLayout layout{VK_NULL_HANDLE};
    VkPipeline pipeline{VK_NULL_HANDLE};
    Reader(VkDevice d, VkDescriptorSetLayout table, VkDescriptorSetLayout out) : device(d)
    {
        auto code = CompileGlsl(kReader, ShaderStage::Compute, "reader.comp");
        REQUIRE(code);
        VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mi.codeSize = code->spirv.size() * 4u; mi.pCode = code->spirv.data();
        VkShaderModule module = VK_NULL_HANDLE;
        REQUIRE(vkCreateShaderModule(d, &mi, nullptr, &module) == VK_SUCCESS);
        const VkDescriptorSetLayout sets[2] = {table, out};
        const VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u};
        VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        li.setLayoutCount = 2u; li.pSetLayouts = sets; li.pushConstantRangeCount = 1u; li.pPushConstantRanges = &range;
        REQUIRE(vkCreatePipelineLayout(d, &li, nullptr, &layout) == VK_SUCCESS);
        VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        ci.layout = layout;
        ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
        REQUIRE(vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline) == VK_SUCCESS);
        vkDestroyShaderModule(d, module, nullptr);
    }
    ~Reader() { vkDestroyPipeline(device, pipeline, nullptr); vkDestroyPipelineLayout(device, layout, nullptr); }
};

void Write(VkDevice d, VkDescriptorSet set, uint32_t element, VkImageView view, VkSampler sampler)
{
    const VkDescriptorImageInfo ii{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = set; w.dstBinding = 0u; w.dstArrayElement = element; w.descriptorCount = 1u;
    w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii;
    vkUpdateDescriptorSets(d, 1u, &w, 0u, nullptr);
}

// What vkEndCommandBuffer returned: by name for the two results these runs can see, otherwise the number.
std::string ResultName(VkResult r)
{
    if (r == VK_SUCCESS) return "VK_SUCCESS";
    if (r == VK_ERROR_VALIDATION_FAILED_EXT) return "VK_ERROR_VALIDATION_FAILED_EXT";
    return std::to_string(static_cast<int>(r));
}

const char* ColourName(const float* c)
{
    if (c[0] > 0.5f && c[1] < 0.5f && c[2] < 0.5f) return "red";
    if (c[0] < 0.5f && c[1] > 0.5f && c[2] < 0.5f) return "green";
    if (c[0] < 0.5f && c[1] < 0.5f && c[2] > 0.5f) return "blue";
    return "something else";
}
} // namespace

TEST_CASE("Lesson 42 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetDescriptorIndexing(true); });
    const VkDevice d = kit->gpu.device.Handle();
    auto sampler = SamplerBuilder().SetFilter(Filter::Nearest).Build(kit->gpu.device);
    REQUIRE(sampler);
    const Image red = Solid(*kit, 1.f, 0.f, 0.f), green = Solid(*kit, 0.f, 1.f, 0.f), blue = Solid(*kit, 0.f, 0.f, 1.f);
    auto busy = ImageBuilder().SetExtent(1024u, 1024u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                    .Build(kit->gpu.device, *kit->allocator);
    REQUIRE(busy);
    auto outLayout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                         .Build(kit->gpu.device);
    REQUIRE(outLayout);
    auto outSets = DescriptorAllocator::Create(kit->gpu.device);
    REQUIRE(outSets);
    auto outSet = outSets->Allocate(*outLayout);
    REQUIRE(outSet);
    Buffer out = FRG::Test::MakeBuffer(*kit, 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *outSet);
    FenceDesc fd;
    auto fence = Fence::Create(kit->gpu.device, fd);
    REQUIRE(fence);
    CommandPoolDesc pd; pd.queueFamily = kit->gpu.device.GraphicsQueue().FamilyIndex(); pd.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    auto pool = CommandPool::Create(kit->gpu.device, pd);
    REQUIRE(pool);
    auto cb = pool->AllocatePrimary();
    REQUIRE(cb);
    {   // the GPU and the validation layer these runs used, as the loader finds them
        uint32_t layerVersion = 0u, n = 0u;
        vkEnumerateInstanceLayerProperties(&n, nullptr);
        std::vector<VkLayerProperties> layers(n);
        vkEnumerateInstanceLayerProperties(&n, layers.data());
        for (const auto& p : layers) if (std::strcmp(p.layerName, "VK_LAYER_KHRONOS_validation") == 0) layerVersion = p.specVersion;
        std::printf("== GPU: %s; validation layer %u.%u.%u\n", kit->gpu.device.Properties().deviceName, VK_API_VERSION_MAJOR(layerVersion),
                    VK_API_VERSION_MINOR(layerVersion), VK_API_VERSION_PATCH(layerVersion));
    }
    (void)Messages();
    {   // that the layer's messages reach this program: a buffer of size 0, which the layer must refuse
        VkBufferCreateInfo bad{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bad.size = 0u; bad.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        VkBuffer buffer = VK_NULL_HANDLE;
        if (vkCreateBuffer(d, &bad, nullptr, &buffer) == VK_SUCCESS) vkDestroyBuffer(d, buffer, nullptr);
        std::printf("== the layer's messages reach this program: a buffer of size 0 gives %s\n", Messages().c_str());
    }

    // ---- the four flags. Each way: a table of 8 (the layout, an update-after-bind pool if the layout asks for one, the
    // set allocated with a variable count of 8); element 0 written red, 1 to 7 left unwritten. Recorded: GPU work that
    // takes a while, then the reader with index 0. After the set is bound and before the submit, element 0, which the
    // dispatch reads, is rewritten blue; while the submit is pending, element 3, which it does not read, is written. Then
    // the result is read: blue is what the rules promise when every flag is there.
    struct Way { const char* what; VkDescriptorBindingFlags flags; };
    const VkDescriptorBindingFlags all = RequiredBindingFlags();
    for (const Way w : {Way{"all four flags", all},
                        Way{"without PARTIALLY_BOUND", all & ~VkDescriptorBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT)},
                        Way{"without UPDATE_AFTER_BIND", all & ~VkDescriptorBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT)},
                        Way{"without UPDATE_UNUSED_WHILE_PENDING", all & ~VkDescriptorBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT)},
                        Way{"without VARIABLE_DESCRIPTOR_COUNT", all & ~VkDescriptorBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT)},
                        Way{"without either update flag", all & ~VkDescriptorBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
                                                                                           VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT)}}) {
        const bool afterBind = (w.flags & VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT) != 0u;
        std::printf("== %s\n", w.what);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u)
                          .SetBindingFlags(w.flags)
                          .AddFlags(afterBind ? VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT : 0u).Build(kit->gpu.device);
        REQUIRE(layout);
        std::printf("  the set layout:   %s\n", Messages().c_str());
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8u)
                        .AddFlags(afterBind ? VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT : 0u).Build(kit->gpu.device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout, 8u);
        std::printf("  the allocation:   %s%s\n", Messages().c_str(), set ? "" : " (and no set)");
        if (!set) continue;
        Write(d, *set, 0u, red.View(), sampler->Handle());
        const Reader reader(d, layout->Handle(), outLayout->Handle());
        (void)Messages();
        REQUIRE(vkResetCommandBuffer(*cb, 0u) == VK_SUCCESS);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(*cb, &bi) == VK_SUCCESS);
        TransitionImage(*cb, busy->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        for (int n = 0; n < 12; ++n) {
            const VkClearColorValue v{{float(n % 2), 0.f, 0.f, 1.f}};
            vkCmdClearColorImage(*cb, busy->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1u, &range);
            TransitionImage(*cb, busy->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        }
        vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, reader.pipeline);
        const VkDescriptorSet both[2] = {*set, *outSet};
        vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, reader.layout, 0u, 2u, both, 0u, nullptr);
        const uint32_t index = 0u;
        vkCmdPushConstants(*cb, reader.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u, &index);
        vkCmdDispatch(*cb, 1u, 1u, 1u);
        RecordHostReadBarrier(*cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
        std::printf("  recording:        %s\n", Messages().c_str());
        Write(d, *set, 0u, blue.View(), sampler->Handle());           // the element it reads, after the bind, before the submit
        std::printf("  element 0 rewritten after the bind: %s\n", Messages().c_str());
        const VkResult ended = vkEndCommandBuffer(*cb);
        std::printf("  the end of recording: %s (vkEndCommandBuffer returned %s)\n", Messages().c_str(), ResultName(ended).c_str());
        VkCommandBufferSubmitInfo ci{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; ci.commandBuffer = *cb;
        VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; si.commandBufferInfoCount = 1u; si.pCommandBufferInfos = &ci;
        const auto submitted = kit->gpu.device.GraphicsQueue().Submit(si, fence->Handle());
        const std::string failed = submitted ? std::string() : " (the submit failed: " + std::string(NameOf(submitted.GetError().Code())) + ")";
        std::printf("  the submit:       %s%s\n", Messages().c_str(), failed.c_str());
        if (!submitted) { (void)kit->gpu.device.WaitIdle(); continue; }
        Write(d, *set, 3u, green.View(), sampler->Handle());          // an element the dispatch does not read, while pending
        std::printf("  element 3 written while pending: %s\n", Messages().c_str());
        REQUIRE(fence->Wait());
        REQUIRE(fence->Reset());
        float c[4];
        std::memcpy(c, out.MappedData(), sizeof c);
        std::printf("  after the wait:   %s; index 0 read %s\n", Messages().c_str(), ColourName(c));
    }

    // ---- an element the dispatch reads, rewritten while it is pending: Lesson 41's slot reused too early, with a real
    // descriptor. The table is the engine's BindlessTable with 0 frames in flight, so that a removed index comes back at
    // once; red is added (index 0) and the dispatch recorded to read it; while it is pending, red is removed and green
    // added, and the table gives it index 0.
    {
        std::printf("== a descriptor the pending dispatch reads, rewritten: BindlessTable with 0 frames in flight\n");
        auto table = BindlessTable::Create(kit->gpu.device, 8u, 0u);
        REQUIRE(table);
        auto first = table->Add(red.View(), sampler->Handle());
        REQUIRE(first);
        const Reader reader(d, table->Layout(), outLayout->Handle());
        (void)Messages();
        REQUIRE(vkResetCommandBuffer(*cb, 0u) == VK_SUCCESS);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(*cb, &bi) == VK_SUCCESS);
        TransitionImage(*cb, busy->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        for (int n = 0; n < 12; ++n) {
            const VkClearColorValue v{{float(n % 2), 0.f, 0.f, 1.f}};
            vkCmdClearColorImage(*cb, busy->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1u, &range);
            TransitionImage(*cb, busy->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        }
        vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, reader.pipeline);
        const VkDescriptorSet both[2] = {table->Handle(), *outSet};
        vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, reader.layout, 0u, 2u, both, 0u, nullptr);
        vkCmdPushConstants(*cb, reader.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u, &*first);
        vkCmdDispatch(*cb, 1u, 1u, 1u);
        RecordHostReadBarrier(*cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
        REQUIRE(vkEndCommandBuffer(*cb) == VK_SUCCESS);
        VkCommandBufferSubmitInfo ci{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; ci.commandBuffer = *cb;
        VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; si.commandBufferInfoCount = 1u; si.pCommandBufferInfos = &ci;
        REQUIRE(kit->gpu.device.GraphicsQueue().Submit(si, fence->Handle()));
        REQUIRE(table->Remove(*first));
        auto second = table->Add(green.View(), sampler->Handle());   // the same index, rewritten while pending
        REQUIRE(second);
        std::printf("  red got index %u; removed while pending, then green got index %u\n", *first, *second);
        REQUIRE(fence->Wait());
        float c[4];
        std::memcpy(c, out.MappedData(), sizeof c);
        std::printf("  the dispatch, recorded to read red, read %s\n", ColourName(c));
        std::printf("  validation: %s\n", Messages().c_str());
    }

    // ---- GroupWrites: 1,000 updates to slots 0 to 1,199, in a shuffled order, some slots twice
    {
        std::vector<BindlessUpdate> updates;
        for (uint32_t k = 0; k < 1000u; ++k) {
            BindlessUpdate u;
            u.index = (k * 7919u) % 1200u;            // spread over the table, out of order
            if (k % 10u == 9u) u.index = updates[k - 1u].index;   // every tenth one the same slot as the one before
            updates.push_back(u);
        }
        const auto runs = GroupWrites(updates);
        uint32_t covered = 0u;
        for (const WriteRun& r : runs) covered += r.count;
        std::printf("== GroupWrites: 1,000 updates, to slots out of order and some twice: %zu writes covering %u slots\n",
                    runs.size(), covered);
    }
    REQUIRE(kit->gpu.device.WaitIdle());
}
