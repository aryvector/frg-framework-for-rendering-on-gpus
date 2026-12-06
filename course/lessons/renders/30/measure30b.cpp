// Lesson 30, Step 18's two counts measured (make30b.py): what the course's GPU does for an allocator that asks the
// driver instead of counting. Pools sized as the tests' allocators size theirs: 7 one-buffer sets from one pool of
// maxSets 2 and 2 storage buffers (SetSetsPerPool(2), 1 storage buffer a set), and 6 two-buffer sets from one pool of
// maxSets 10 and 10 storage buffers (SetSetsPerPool(10), 1 storage buffer a set): every result, and the layer's word.
// make30b.py and the reference engine are not in your copy; make30b.out is the run.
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

TEST_CASE("Lesson 30 measurements, Step 18")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto kit = FRG::Test::MakeKit();
    const VkDevice dev = kit->gpu.device.Handle();
    char t[300];
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        const VkDescriptorPool pool = RawPool(dev, 2u, 2u);
        std::string results;
        gSink->Clear();
        for (int i = 0; i < 7; ++i) {
            VkDescriptorSet s{};
            results += (i ? ", " : "") + std::to_string(int(AllocateOne(dev, pool, layout, &s)));
        }
        std::snprintf(t, sizeof t, "one pool of maxSets 2 and 2 storage buffers: seven one-buffer sets asked for, results %s", results.c_str());
        Report(t);
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    {
        const VkDescriptorSetLayoutBinding two[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                     {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        ci.bindingCount = 2u; ci.pBindings = two;
        VkDescriptorSetLayout layout = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorSetLayout(dev, &ci, nullptr, &layout) == VK_SUCCESS);
        const VkDescriptorPool pool = RawPool(dev, 10u, 10u);
        std::string results;
        gSink->Clear();
        for (int i = 0; i < 6; ++i) {
            VkDescriptorSet s{};
            results += (i ? ", " : "") + std::to_string(int(AllocateOne(dev, pool, layout, &s)));
        }
        std::snprintf(t, sizeof t, "one pool of maxSets 10 and 10 storage buffers: six two-buffer sets (12 buffers) asked for, results %s", results.c_str());
        Report(t);
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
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
}
