// Lesson 30's measurements on the course's GPU, built against the reference engine (make.py): the device's descriptor
// limits, a set used by a compute shader, what the validation layer says of a layout that disagrees with the shader and
// of a set left unwritten, and what the driver does when a pool runs out. make.py and the reference engine are not in
// your copy; make.out is the run.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

namespace {
std::shared_ptr<MemorySink> gSink;

// The validation messages since the last call: each VUID (or UNASSIGNED id) with the call it was raised in.
void Report(const char* title)
{
    std::printf("== %s\n", title);
    bool any = false;
    for (const auto& r : gSink->Records()) {
        // Two layouts of the layer's message: an older layer's "Validation Error: [ VUID-... ] ... | vkCall(): ...", and
        // 1.4.357's "vkCall(): ... (https://...#VUID-...)", whose VUID is only in the specification link at the end.
        const std::string& m = r.message;
        const auto v = m.find("VUID"), u = m.find("UNASSIGNED");
        const auto at = v != std::string::npos ? v : u;
        std::string line;
        if (at != std::string::npos)
            line = m.substr(at, m.find_first_of(" ])\n", at) - at);
        else if (r.category == "Validation" && r.level >= LogLevel::Warning)
            line = "a message with no VUID: " + m.substr(0, std::min<size_t>(m.find('\n'), 120));
        else
            continue;
        any = true;
        const auto call = m.find("| vk");
        const auto from = call != std::string::npos ? call + 2 : (m.rfind("vk", 0) == 0 ? 0 : std::string::npos);
        if (from != std::string::npos && m.find("()", from) != std::string::npos)
            line += ", in " + m.substr(from, m.find("()", from) + 2 - from);
        // The level: the tests' messenger stops only what the layer reports as an error (GpuDevice.hpp).
        std::printf("  validation (%s): %s\n", std::string(NameOf(r.level)).c_str(), line.c_str());
    }
    if (!any) std::printf("  validation: nothing\n");
    gSink->Clear();
}
VkDescriptorSetLayout RawLayout(VkDevice d, VkDescriptorType type)
{
    VkDescriptorSetLayoutBinding b{0u, type, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    ci.bindingCount = 1u; ci.pBindings = &b;
    VkDescriptorSetLayout l = VK_NULL_HANDLE;
    REQUIRE(vkCreateDescriptorSetLayout(d, &ci, nullptr, &l) == VK_SUCCESS);
    return l;
}
VkDescriptorPool RawPool(VkDevice d, uint32_t maxSets, uint32_t storageBuffers)
{
    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, storageBuffers};
    VkDescriptorPoolCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    ci.maxSets = maxSets; ci.poolSizeCount = 1u; ci.pPoolSizes = &size;
    VkDescriptorPool p = VK_NULL_HANDLE;
    REQUIRE(vkCreateDescriptorPool(d, &ci, nullptr, &p) == VK_SUCCESS);
    return p;
}
VkResult AllocateOne(VkDevice d, VkDescriptorPool pool, VkDescriptorSetLayout layout, VkDescriptorSet* out)
{
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = pool; ai.descriptorSetCount = 1u; ai.pSetLayouts = &layout;
    return vkAllocateDescriptorSets(d, &ai, out);
}
} // namespace

TEST_CASE("Lesson 30 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto kit = FRG::Test::MakeKit();
    const VkDevice dev = kit->gpu.device.Handle();
    // The tests' own messenger stops in the layer every call the layer reports as an error (GpuDevice.hpp,
    // StopReportedCalls), so no driver is handed one. It is on for every measurement here, as under the tests; for the
    // three creates below it is also switched off for a second call, to see what the driver does when it is handed it.
    const auto messengerOff = [&] { kit->gpu.stop = FRG::Test::StopReportedCalls(); };
    const auto messengerOn = [&] { kit->gpu.stop = FRG::Test::StopReportedCalls(kit->gpu.instance.Handle()); };
    const VkPhysicalDeviceLimits& l = kit->gpu.device.Properties().limits;
    std::printf("== the course's GPU: %s, descriptor limits\n", kit->gpu.device.Properties().deviceName);
    std::printf("  maxBoundDescriptorSets %u\n", l.maxBoundDescriptorSets);
    std::printf("  maxPerStageDescriptorUniformBuffers %u, StorageBuffers %u, SampledImages %u, Samplers %u, StorageImages %u\n",
                l.maxPerStageDescriptorUniformBuffers, l.maxPerStageDescriptorStorageBuffers, l.maxPerStageDescriptorSampledImages,
                l.maxPerStageDescriptorSamplers, l.maxPerStageDescriptorStorageImages);
    std::printf("  maxPerStageResources %u, maxDescriptorSetSamplers %u, maxDescriptorSetStorageBuffers %u\n",
                l.maxPerStageResources, l.maxDescriptorSetSamplers, l.maxDescriptorSetStorageBuffers);
    std::printf("  maxPushConstantsSize %u\n", l.maxPushConstantsSize);
    gSink->Clear();

    // ---- the whole path, by hand: layout, pool, set, write, pipeline, dispatch
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        const VkDescriptorPool pool = RawPool(dev, 1u, 1u);
        VkDescriptorSet set = VK_NULL_HANDLE;
        REQUIRE(AllocateOne(dev, pool, layout, &set) == VK_SUCCESS);
        Buffer out = FRG::Test::MakeBuffer(*kit, 256u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        std::memset(out.MappedData(), 0, 1024u);
        FRG::Test::RawWriteBuffer(dev, set, 0u, out.Handle());
        {
            const FRG::Test::RawCompute compute(dev, FRG::Test::k_fill_comp, layout);
            compute.Dispatch(*kit, set, 4u);
        }
        const auto v = FRG::Test::Words(out, 256u);
        uint32_t right = 0;
        for (uint32_t i = 0; i < 256u; ++i) right += v[i] == i * 7u + 1u ? 1u : 0u;
        char t[200];
        std::snprintf(t, sizeof t, "fill.comp through set 0, binding 0: %u of 256 words as the shader wrote them", right);
        Report(t);
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- a layout that disagrees with the shader: a uniform buffer where the shader has a storage buffer
    {
        const VkDescriptorSetLayout wrong = RawLayout(dev, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
        VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mi.codeSize = sizeof FRG::Test::k_fill_comp; mi.pCode = FRG::Test::k_fill_comp;
        VkShaderModule module = VK_NULL_HANDLE;
        REQUIRE(vkCreateShaderModule(dev, &mi, nullptr, &module) == VK_SUCCESS);
        VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        li.setLayoutCount = 1u; li.pSetLayouts = &wrong;
        VkPipelineLayout pl = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(dev, &li, nullptr, &pl) == VK_SUCCESS);
        VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        ci.layout = pl; ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        ci.stage.module = module; ci.stage.pName = "main";
        gSink->Clear();
        VkPipeline p = VK_NULL_HANDLE;
        const VkResult r = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1u, &ci, nullptr, &p);
        char t[200];
        std::snprintf(t, sizeof t, "fill.comp's storage buffer with a layout of a uniform buffer, the tests' messenger on: vkCreateComputePipelines returned %d, %s", int(r),
                      p != VK_NULL_HANDLE ? "a pipeline made" : "no pipeline");
        Report(t);
        messengerOff();
        gSink->Clear();
        VkPipeline pOff = VK_NULL_HANDLE;
        const VkResult rOff = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1u, &ci, nullptr, &pOff);
        std::snprintf(t, sizeof t, "the same, the tests' messenger switched off: vkCreateComputePipelines returned %d, %s", int(rOff),
                      pOff != VK_NULL_HANDLE ? "a pipeline made" : "no pipeline");
        Report(t);
        messengerOn();
        vkDestroyPipeline(dev, pOff, nullptr);
        // and with an empty layout: no binding 0 at all
        VkDescriptorSetLayoutCreateInfo none{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        VkDescriptorSetLayout empty = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorSetLayout(dev, &none, nullptr, &empty) == VK_SUCCESS);
        VkPipelineLayoutCreateInfo li2{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        li2.setLayoutCount = 1u; li2.pSetLayouts = &empty;
        VkPipelineLayout pl2 = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(dev, &li2, nullptr, &pl2) == VK_SUCCESS);
        ci.layout = pl2;
        VkPipeline p2 = VK_NULL_HANDLE;
        gSink->Clear();
        const VkResult r2 = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1u, &ci, nullptr, &p2);
        std::snprintf(t, sizeof t, "the same shader with a set layout that has no binding 0, the tests' messenger on: vkCreateComputePipelines returned %d, %s", int(r2),
                      p2 != VK_NULL_HANDLE ? "a pipeline made" : "no pipeline");
        Report(t);
        messengerOff();
        gSink->Clear();
        VkPipeline p2Off = VK_NULL_HANDLE;
        const VkResult r2Off = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1u, &ci, nullptr, &p2Off);
        std::snprintf(t, sizeof t, "the same, the tests' messenger switched off: vkCreateComputePipelines returned %d, %s", int(r2Off),
                      p2Off != VK_NULL_HANDLE ? "a pipeline made" : "no pipeline");
        Report(t);
        messengerOn();
        vkDestroyPipeline(dev, p2Off, nullptr);
        vkDestroyPipeline(dev, p, nullptr); vkDestroyPipeline(dev, p2, nullptr);
        vkDestroyPipelineLayout(dev, pl, nullptr); vkDestroyPipelineLayout(dev, pl2, nullptr);
        vkDestroyDescriptorSetLayout(dev, wrong, nullptr); vkDestroyDescriptorSetLayout(dev, empty, nullptr);
        vkDestroyShaderModule(dev, module, nullptr);
    }
    // ---- a set allocated and bound, its binding never written: recorded, not submitted
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        const VkDescriptorPool pool = RawPool(dev, 1u, 1u);
        VkDescriptorSet set = VK_NULL_HANDLE;
        REQUIRE(AllocateOne(dev, pool, layout, &set) == VK_SUCCESS);
        const FRG::Test::RawCompute compute(dev, FRG::Test::k_fill_comp, layout);
        auto cb = kit->pool->AllocatePrimary();
        REQUIRE(cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        gSink->Clear();
        vkBeginCommandBuffer(*cb, &bi);
        vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
        vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(*cb, 1u, 1u, 1u);
        vkEndCommandBuffer(*cb);
        Report("a set whose binding 0 was never written, bound and dispatched, the tests' messenger on (recorded only, never submitted)");
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- a pool of 2 sets (and 10 storage buffers): a third set; then a pool of 1 storage buffer: a second set
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        const VkDescriptorPool pool = RawPool(dev, 2u, 10u);
        VkDescriptorSet s[3]{};
        gSink->Clear();
        const VkResult a = AllocateOne(dev, pool, layout, &s[0]), b = AllocateOne(dev, pool, layout, &s[1]),
                       c = AllocateOne(dev, pool, layout, &s[2]);
        char t[200];
        std::snprintf(t, sizeof t, "a pool of maxSets 2 (and 10 storage buffers): three sets asked for, results %d, %d, %d", int(a), int(b), int(c));
        Report(t);
        const VkDescriptorPool small = RawPool(dev, 10u, 1u);
        VkDescriptorSet u[2]{};
        gSink->Clear();
        const VkResult d = AllocateOne(dev, small, layout, &u[0]), e = AllocateOne(dev, small, layout, &u[1]);
        std::snprintf(t, sizeof t, "a pool of 1 storage buffer (and maxSets 10): two one-buffer sets asked for, results %d, %d", int(d), int(e));
        Report(t);
        std::printf("  (VK_ERROR_OUT_OF_POOL_MEMORY is %d)\n", int(VK_ERROR_OUT_OF_POOL_MEMORY));
        REQUIRE(vkResetDescriptorPool(dev, pool, 0u) == VK_SUCCESS);
        VkDescriptorSet again{};
        gSink->Clear();
        const VkResult f = AllocateOne(dev, pool, layout, &again);
        std::snprintf(t, sizeof t, "the first pool after vkResetDescriptorPool: one set asked for, result %d", int(f));
        Report(t);
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorPool(dev, small, nullptr);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- a set layout that declares binding 0 twice (VUID 00279): does the driver make it?
    {
        const VkDescriptorSetLayoutBinding twice[2] = {{0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                       {0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        ci.bindingCount = 2u; ci.pBindings = twice;
        VkDescriptorSetLayout l = VK_NULL_HANDLE;
        gSink->Clear();
        const VkResult r = vkCreateDescriptorSetLayout(dev, &ci, nullptr, &l);
        char t[200];
        std::snprintf(t, sizeof t, "binding 0 declared twice, the tests' messenger on: vkCreateDescriptorSetLayout returned %d, %s", int(r),
                      l != VK_NULL_HANDLE ? "a set layout made" : "no set layout");
        Report(t);
        if (l != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(dev, l, nullptr);
        messengerOff();
        gSink->Clear();
        VkDescriptorSetLayout lOff = VK_NULL_HANDLE;
        const VkResult rOff = vkCreateDescriptorSetLayout(dev, &ci, nullptr, &lOff);
        std::snprintf(t, sizeof t, "the same, the tests' messenger switched off: vkCreateDescriptorSetLayout returned %d, %s", int(rOff),
                      lOff != VK_NULL_HANDLE ? "a set layout made" : "no set layout");
        Report(t);
        messengerOn();
        if (lOff != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(dev, lOff, nullptr);
    }
    {
        // Which validation layer said what is above (the page names it beside the layer's words).
        uint32_t layerCount = 0u;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> found(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, found.data());
        for (const VkLayerProperties& lp : found)
            if (std::string(lp.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("== the validation layer: %s %u.%u.%u\n", lp.layerName, VK_API_VERSION_MAJOR(lp.specVersion),
                            VK_API_VERSION_MINOR(lp.specVersion), VK_API_VERSION_PATCH(lp.specVersion));
    }
    // Ends here, the device not destroyed: after the invalid layout above, Linux's lavapipe crashes in vkDestroyDevice.
    std::fflush(stdout);
    std::_Exit(0);
}
