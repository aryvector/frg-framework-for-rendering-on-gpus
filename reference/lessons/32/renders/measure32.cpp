// Lesson 32's measurements on the course's GPU, built against the reference engine (make.py): push descriptors (the
// extension, the limit, a set layout for them and what the validation layer says of wrong ones), dynamic offsets
// (one set, two offsets, two regions filled; a wrong count and a misaligned offset), and descriptor copies.
// It needs the reference engine and make.py, which are not in your copy; its output is make.out.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Resources/Image.hpp>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

namespace {
std::shared_ptr<MemorySink> gSink;

// A validation message as its VUID (or UNASSIGNED id) and the call it was raised in: on one line when that fits in 86
// characters, the call on a line of its own when not, and left out when the VUID names the call already. The layer names
// the VUID in brackets, or (1.4.357's layers) only in the specification link that ends its message, closed by ")"; the
// call follows "| " in the older messages and starts the newer ones ("vkUpdateDescriptorSets(): ..."). A message from
// the layer that names neither id is printed as "(no id)" and its first words, so that it is never left out.
void PrintMessage(const std::string& m)
{
    const auto v = m.find("VUID"), u = m.find("UNASSIGNED");
    const auto at = v != std::string::npos ? v : u;
    std::string id;
    if (at != std::string::npos) id = m.substr(at, m.find_first_of(" ])\n", at) - at);
    else {
        id = "(no id) " + m.substr(0, 100);
        for (char& ch : id) if (ch == '\n' || ch == '\r') ch = ' ';
    }
    std::string call;
    if (const auto c = m.find("| vk"); c != std::string::npos) call = m.substr(c + 2, m.find("()", c) - (c + 2));
    else if (const auto open = m.find("(): "); open != std::string::npos) {
        size_t start = open;
        while (start > 0 && (std::isalnum(static_cast<unsigned char>(m[start - 1])) || m[start - 1] == '_')) --start;
        if (m.compare(start, 2, "vk") == 0) call = m.substr(start, open - start);
    }
    if (call.empty() || id.rfind("VUID-" + call + "-", 0) == 0) std::printf("  validation: %s\n", id.c_str());
    else if (14u + id.size() + call.size() + 3u <= 86u) std::printf("  validation: %s (%s)\n", id.c_str(), call.c_str());
    else std::printf("  validation: %s\n    (in %s)\n", id.c_str(), call.c_str());
}
void Report(const char* title, const std::string& detail = {})
{
    std::printf("== %s\n", title);
    if (!detail.empty()) std::printf("  %s\n", detail.c_str());
    bool any = false;
    for (const auto& r : gSink->Records()) {
        if (r.category != "Validation" && r.message.find("VUID") == std::string::npos &&
            r.message.find("UNASSIGNED") == std::string::npos) continue;
        any = true;
        PrintMessage(r.message);
    }
    if (!any) std::printf("  validation: nothing\n");
    gSink->Clear();
    std::fflush(stdout);
}
VkResult gLastLayoutResult = VK_SUCCESS;
bool gQuietLayouts = false;   // set while a case prints the result of a set layout it makes
VkDescriptorSetLayout RawLayout(VkDevice d, std::vector<VkDescriptorSetLayoutBinding> b, VkDescriptorSetLayoutCreateFlags flags = 0u)
{
    VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    ci.flags = flags; ci.bindingCount = uint32_t(b.size()); ci.pBindings = b.data();
    VkDescriptorSetLayout l = VK_NULL_HANDLE;
    gLastLayoutResult = vkCreateDescriptorSetLayout(d, &ci, nullptr, &l);
    if (gLastLayoutResult != VK_SUCCESS && !gQuietLayouts) std::printf("  vkCreateDescriptorSetLayout: result %d\n", int(gLastLayoutResult));
    return l;
}
VkDescriptorSetLayoutBinding B(uint32_t n, VkDescriptorType t, uint32_t count = 1u)
{
    return VkDescriptorSetLayoutBinding{n, t, count, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
}
VkDescriptorPool Pool(VkDevice d)
{
    const VkDescriptorPoolSize sizes[] = {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 16u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 16u}};
    VkDescriptorPoolCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    ci.maxSets = 16u; ci.poolSizeCount = 2u; ci.pPoolSizes = sizes;
    VkDescriptorPool p = VK_NULL_HANDLE;
    REQUIRE(vkCreateDescriptorPool(d, &ci, nullptr, &p) == VK_SUCCESS);
    return p;
}
VkDescriptorSet Allocate(VkDevice d, VkDescriptorPool p, VkDescriptorSetLayout l)
{
    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = p; ai.descriptorSetCount = 1u; ai.pSetLayouts = &l;
    VkDescriptorSet s = VK_NULL_HANDLE;
    REQUIRE(vkAllocateDescriptorSets(d, &ai, &s) == VK_SUCCESS);
    return s;
}
bool Filled(const Buffer& b, uint32_t firstWord)
{
    const auto v = FRG::Test::Words(b, firstWord + 256u);
    for (uint32_t i = 0; i < 256u; ++i) if (v[firstWord + i] != i * 7u + 1u) return false;
    return true;
}
// Records with `record`, submits by hand (so a validation message is reported here, not turned into a failure), waits.
void RunByHand(FRG::Test::Kit& kit, const std::function<void(VkCommandBuffer)>& record)
{
    auto cb = kit.pool->AllocatePrimary();
    REQUIRE(cb);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(*cb, &bi);
    record(*cb);
    RecordHostReadBarrier(*cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    vkEndCommandBuffer(*cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u; si.pCommandBuffers = &*cb;
    REQUIRE(vkQueueSubmit(kit.gpu.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE) == VK_SUCCESS);
    vkQueueWaitIdle(kit.gpu.device.GraphicsQueue().Handle());
}
// Step 6: four rules of push set layouts broken, each with its VkResult, whether the object was made, and what the
// layer said. Run twice: in the main run, under the tests' messenger that stops every call the layer reports an error
// for, and in "Lesson 32 let through", without it.
void PushLayoutRules(FRG::Test::Kit& kit, uint32_t maxPush)
{
    const VkDevice dev = kit.gpu.device.Handle();
    char t[240];
    gQuietLayouts = true;
    const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)},
                                                   VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    REQUIRE(layout != VK_NULL_HANDLE);
    gSink->Clear();
    {
        const VkDescriptorPool pool = Pool(dev);
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pool; ai.descriptorSetCount = 1u; ai.pSetLayouts = &layout;
        VkDescriptorSet s = VK_NULL_HANDLE;
        const VkResult r = vkAllocateDescriptorSets(dev, &ai, &s);
        std::snprintf(t, sizeof t, "a set allocated from a pool with a push set layout: result %d, %s", int(r),
                      s != VK_NULL_HANDLE ? "a set" : "no set");
        Report(t);
        vkDestroyDescriptorPool(dev, pool, nullptr);
    }
    const VkDescriptorSetLayout dyn = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)},
                                                VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    std::snprintf(t, sizeof t, "a push set layout with a dynamic storage buffer: result %d, %s", int(gLastLayoutResult),
                  dyn != VK_NULL_HANDLE ? "a set layout" : "no set layout");
    Report(t);
    if (dyn) vkDestroyDescriptorSetLayout(dev, dyn, nullptr);
    const VkDescriptorSetLayout big = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, maxPush + 1u)},
                                                VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    std::snprintf(t, sizeof t, "a push set layout of %u descriptors, one over maxPushDescriptors: result %d, %s", maxPush + 1u,
                  int(gLastLayoutResult), big != VK_NULL_HANDLE ? "a set layout" : "no set layout");
    Report(t);
    if (big) vkDestroyDescriptorSetLayout(dev, big, nullptr);
    const VkDescriptorSetLayout second = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)},
                                                   VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    REQUIRE(second != VK_NULL_HANDLE);
    gSink->Clear();
    const VkDescriptorSetLayout both[2] = {layout, second};
    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    li.setLayoutCount = 2u; li.pSetLayouts = both;
    VkPipelineLayout pl = VK_NULL_HANDLE;
    const VkResult r = vkCreatePipelineLayout(dev, &li, nullptr, &pl);
    std::snprintf(t, sizeof t, "a pipeline layout with two push set layouts: result %d, %s", int(r),
                  pl != VK_NULL_HANDLE ? "a pipeline layout" : "no pipeline layout");
    Report(t);
    if (pl) vkDestroyPipelineLayout(dev, pl, nullptr);
    vkDestroyDescriptorSetLayout(dev, second, nullptr);
    vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    gQuietLayouts = false;
}
// Step 8: a set's binding 0 copied onto itself (00349), on a set of its own.
void CopyOntoItself(FRG::Test::Kit& kit)
{
    const VkDevice dev = kit.gpu.device.Handle();
    Buffer buffer = FRG::Test::MakeBuffer(kit, 4096u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
    const VkDescriptorPool pool = Pool(dev);
    const VkDescriptorSet a = Allocate(dev, pool, layout);
    const VkDescriptorBufferInfo info{buffer.Handle(), 0u, 1024u};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = a; w.dstBinding = 0u; w.descriptorCount = 1u; w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &info;
    vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
    VkCopyDescriptorSet copy{VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET};
    copy.srcSet = a; copy.srcBinding = 0u; copy.dstSet = a; copy.dstBinding = 0u; copy.descriptorCount = 1u;
    gSink->Clear();
    vkUpdateDescriptorSets(dev, 0u, nullptr, 1u, &copy);
    Report("set A's binding 0 copied onto itself");
    vkDestroyDescriptorPool(dev, pool, nullptr);
    vkDestroyDescriptorSetLayout(dev, layout, nullptr);
}
} // namespace

TEST_CASE("Lesson 32 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME); });
    const VkDevice dev = kit->gpu.device.Handle();
    const VkPhysicalDeviceLimits& l = kit->gpu.device.Properties().limits;
    VkPhysicalDevicePushDescriptorPropertiesKHR push{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_DESCRIPTOR_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    props.pNext = &push;
    vkGetPhysicalDeviceProperties2(kit->gpu.device.PhysicalHandle(), &props);
    uint32_t loader = 0u;
    vkEnumerateInstanceVersion(&loader);
    std::printf("== the course's GPU: %s, dynamic buffer limits\n", kit->gpu.device.Properties().deviceName);
    std::printf("  maxDescriptorSetUniformBuffersDynamic %u\n", l.maxDescriptorSetUniformBuffersDynamic);
    std::printf("  maxDescriptorSetStorageBuffersDynamic %u\n", l.maxDescriptorSetStorageBuffersDynamic);
    std::printf("  minUniformBufferOffsetAlignment %llu, minStorageBufferOffsetAlignment %llu\n",
                (unsigned long long)l.minUniformBufferOffsetAlignment, (unsigned long long)l.minStorageBufferOffsetAlignment);
    std::printf("== the loader, and the device made with VK_KHR_push_descriptor\n");
    std::printf("  the loader offers Vulkan %u.%u.%u\n", VK_API_VERSION_MAJOR(loader), VK_API_VERSION_MINOR(loader), VK_API_VERSION_PATCH(loader));
    {
        // Which validation layer says what follows (the page names it beside the layer's words), as Lesson 26 prints it.
        uint32_t layerCount = 0u;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> found(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, found.data());
        for (const VkLayerProperties& layer : found)
            if (std::string(layer.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("  the validation layer: %s %u.%u.%u\n", layer.layerName, VK_API_VERSION_MAJOR(layer.specVersion),
                            VK_API_VERSION_MINOR(layer.specVersion), VK_API_VERSION_PATCH(layer.specVersion));
    }
    std::printf("  maxPushDescriptors %u\n", push.maxPushDescriptors);
    const auto cmdPush = reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(vkGetDeviceProcAddr(dev, "vkCmdPushDescriptorSetKHR"));
    std::printf("  vkGetDeviceProcAddr(\"vkCmdPushDescriptorSetKHR\"): %s\n", cmdPush ? "found" : "null");
    gSink->Clear();
    REQUIRE(cmdPush);

    Buffer out = FRG::Test::MakeBuffer(*kit, 8192u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    char t[240];

    // ---- push descriptors: a set layout made for them, fill.comp's buffer pushed into the command buffer
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)},
                                                       VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
        Report("a set layout with PUSH_DESCRIPTOR_BIT and one storage buffer");
        std::memset(out.MappedData(), 0, 8192u);
        const FRG::Test::RawCompute compute(dev, FRG::Test::k_fill_comp, layout);
        const VkDescriptorBufferInfo info{out.Handle(), 1024u, 1024u};
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            w.dstBinding = 0u; w.descriptorCount = 1u; w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &info;
            cmdPush(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &w);
            vkCmdDispatch(cb, 4u, 1u, 1u);
        });
        Report("fill.comp through a pushed storage buffer at offset 1024, with no set and no pool",
               std::string("words 256 to 511 ") + (Filled(out, 256u) ? "filled" : "NOT filled"));
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            cmdPush(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 0u, nullptr);
        });
        Report("a push of no writes (recorded, nothing dispatched)");
        // (A push at set 1 of this one-set pipeline layout, VUID-vkCmdPushDescriptorSet-set-00364, is measured on its
        // own, each run a process of its own: PushAtSetOne, at the end of this file.)
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- Step 6: a set allocated with a push set layout, and push set layouts that are not allowed
    PushLayoutRules(*kit, push.maxPushDescriptors);
    // ---- dynamic offsets: one set, a dynamic storage buffer of 1024 bytes, two dispatches at two offsets
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)});
        const VkDescriptorPool pool = Pool(dev);
        const VkDescriptorSet set = Allocate(dev, pool, layout);
        const VkDescriptorBufferInfo info{out.Handle(), 0u, 1024u};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set; w.dstBinding = 0u; w.descriptorCount = 1u; w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC; w.pBufferInfo = &info;
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        std::memset(out.MappedData(), 0, 8192u);
        const FRG::Test::RawCompute compute(dev, FRG::Test::k_fill_comp, layout);
        gSink->Clear();
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            for (const uint32_t offset : {2048u, 6144u}) {
                vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 1u, &offset);
                vkCmdDispatch(cb, 4u, 1u, 1u);
            }
        });
        std::snprintf(t, sizeof t, "words 512 to 767 %s, 1536 to 1791 %s, 0 to 255 %s",
                      Filled(out, 512u) ? "filled" : "not filled", Filled(out, 1536u) ? "filled" : "not filled", Filled(out, 0u) ? "filled" : "untouched");
        Report("one set written once (offset 0, range 1024), bound at dynamic offsets 2048, 6144", t);
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 0u, nullptr);
        });
        Report("the same set bound with no dynamic offset (recorded, nothing dispatched)");
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            const uint32_t odd = uint32_t(l.minStorageBufferOffsetAlignment / 2u);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 1u, &odd);
        });
        std::snprintf(t, sizeof t, "bound at dynamic offset %llu (recorded, nothing dispatched)", (unsigned long long)(l.minStorageBufferOffsetAlignment / 2u));
        Report(t);
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            const uint32_t past = 8192u - 512u;                      // offset + range (1024) past the 8192-byte buffer
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 1u, &past);
        });
        Report("bound at dynamic offset 7680: offset plus the range of 1024 is past the 8192 bytes");
        const VkDescriptorSet whole = Allocate(dev, pool, layout);
        const VkDescriptorBufferInfo all{out.Handle(), 0u, VK_WHOLE_SIZE};
        w.dstSet = whole; w.pBufferInfo = &all;
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        gSink->Clear();
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            const uint32_t offset = 2048u;
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &whole, 1u, &offset);
        });
        Report("range VK_WHOLE_SIZE written, bound at dynamic offset 2048 (recorded only)");
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- descriptor copies: set A written, copied into set B, B used
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        const VkDescriptorSetLayout other = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)});
        const VkDescriptorPool pool = Pool(dev);
        const VkDescriptorSet a = Allocate(dev, pool, layout), b = Allocate(dev, pool, layout), c = Allocate(dev, pool, other);
        const VkDescriptorBufferInfo info{out.Handle(), 4096u, 1024u};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = a; w.dstBinding = 0u; w.descriptorCount = 1u; w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &info;
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        VkCopyDescriptorSet copy{VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET};
        copy.srcSet = a; copy.srcBinding = 0u; copy.dstSet = b; copy.dstBinding = 0u; copy.descriptorCount = 1u;
        gSink->Clear();
        vkUpdateDescriptorSets(dev, 0u, nullptr, 1u, &copy);
        Report("set A's binding 0 copied into set B's");
        std::memset(out.MappedData(), 0, 8192u);
        const FRG::Test::RawCompute compute(dev, FRG::Test::k_fill_comp, layout);
        RunByHand(*kit, [&](VkCommandBuffer cb) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &b, 0u, nullptr);
            vkCmdDispatch(cb, 4u, 1u, 1u);
        });
        Report("fill.comp through set B", std::string("words 1024 to 1279 (A's range) ") + (Filled(out, 1024u) ? "filled" : "NOT filled"));
        copy.dstSet = c;
        vkUpdateDescriptorSets(dev, 0u, nullptr, 1u, &copy);
        Report("the same copy into a set whose binding 0 is a dynamic storage buffer");
        copy.dstSet = a; copy.srcSet = a;
        vkUpdateDescriptorSets(dev, 0u, nullptr, 1u, &copy);
        Report("set A's binding 0 copied onto itself");
        // a copy into a set that a recorded command buffer binds, then that command buffer submitted
        std::memset(out.MappedData(), 0, 8192u);
        auto cb = kit->pool->AllocatePrimary();
        REQUIRE(cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(*cb, &bi);
        vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
        vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &b, 0u, nullptr);
        vkCmdDispatch(*cb, 4u, 1u, 1u);
        RecordHostReadBarrier(*cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
        vkEndCommandBuffer(*cb);
        copy.srcSet = a; copy.dstSet = b;
        vkUpdateDescriptorSets(dev, 0u, nullptr, 1u, &copy);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u; si.pCommandBuffers = &*cb;
        const VkResult submitted = vkQueueSubmit(kit->gpu.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(kit->gpu.device.GraphicsQueue().Handle());
        std::snprintf(t, sizeof t, "vkQueueSubmit returned %d", int(submitted));
        Report("set B bound in a recorded command buffer, copied into, then submitted", t);
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
        vkDestroyDescriptorSetLayout(dev, other, nullptr);
    }
    // ---- a copy into a SAMPLER binding whose set layout has an immutable sampler
    {
        VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        VkSampler sampler = VK_NULL_HANDLE;
        REQUIRE(vkCreateSampler(dev, &sci, nullptr, &sampler) == VK_SUCCESS);
        const VkDescriptorSetLayout plain = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_SAMPLER)});
        VkDescriptorSetLayoutBinding fixed = B(0u, VK_DESCRIPTOR_TYPE_SAMPLER);
        fixed.pImmutableSamplers = &sampler;
        const VkDescriptorSetLayout immutable = RawLayout(dev, {fixed});
        const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_SAMPLER, 4u};
        VkDescriptorPoolCreateInfo pci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pci.maxSets = 4u; pci.poolSizeCount = 1u; pci.pPoolSizes = &size;
        VkDescriptorPool pool = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorPool(dev, &pci, nullptr, &pool) == VK_SUCCESS);
        const VkDescriptorSet src = Allocate(dev, pool, plain), dst = Allocate(dev, pool, immutable);
        const VkDescriptorImageInfo info{sampler, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = src; w.dstBinding = 0u; w.descriptorCount = 1u; w.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w.pImageInfo = &info;
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        gSink->Clear();
        VkCopyDescriptorSet copy{VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET};
        copy.srcSet = src; copy.srcBinding = 0u; copy.dstSet = dst; copy.dstBinding = 0u; copy.descriptorCount = 1u;
        vkUpdateDescriptorSets(dev, 0u, nullptr, 1u, &copy);
        Report("a sampler copied into a SAMPLER binding whose set layout has an immutable sampler");
        vkDestroyDescriptorPool(dev, pool, nullptr);
        vkDestroyDescriptorSetLayout(dev, plain, nullptr);
        vkDestroyDescriptorSetLayout(dev, immutable, nullptr);
        vkDestroySampler(dev, sampler, nullptr);
    }
}

// ---- a copy from a binding declared with a count of 0 (VUID 12533 in Vulkan 1.4's specification), into a binding of
// set B that holds one. make.py runs it in processes of its own, so that whatever the driver does with it touches no
// other measurement: the title is printed before the call, each message as the layer raises it, and a line after it.
VKAPI_ATTR VkBool32 VKAPI_CALL PrintAtOnce(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (data && data->pMessage) { PrintMessage(data->pMessage); std::fflush(stdout); }
    return VK_FALSE;
}
// ---- Step 6's four cases and Step 8's copy onto itself again, let through: the tests' own messenger (GpuDevice.hpp's
// StopReportedCalls, in every kit), which stops every call the layer reports an error for, is removed, so that the
// layer passes each call on to the driver after its report. make.py runs it in a process of its own.
TEST_CASE("Lesson 32 let through")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME); });
    kit->gpu.stop = FRG::Test::StopReportedCalls();
    VkPhysicalDevicePushDescriptorPropertiesKHR push{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_DESCRIPTOR_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    props.pNext = &push;
    vkGetPhysicalDeviceProperties2(kit->gpu.device.PhysicalHandle(), &props);
    std::printf("== let through: the tests' stopping messenger removed\n");
    std::fflush(stdout);
    gSink->Clear();
    PushLayoutRules(*kit, push.maxPushDescriptors);
    CopyOntoItself(*kit);
}
TEST_CASE("Lesson 32 copy from count 0")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
    const VkDevice dev = kit->gpu.device.Handle();
    const VkInstance instance = kit->gpu.instance.Handle();
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    REQUIRE((create && destroy));   // the measurement is of the validation layer: it must be there
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
    mci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mci.pfnUserCallback = PrintAtOnce;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    REQUIRE(create(instance, &mci, nullptr, &messenger) == VK_SUCCESS);
    const VkDescriptorSetLayout from = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0u),
                                                       B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
    const VkDescriptorSetLayout to = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
    const VkDescriptorPool pool = Pool(dev);
    const VkDescriptorSet a = Allocate(dev, pool, from), b = Allocate(dev, pool, to);
    VkCopyDescriptorSet copy{VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET};
    copy.srcSet = a; copy.srcBinding = 0u; copy.dstSet = b; copy.dstBinding = 0u; copy.descriptorCount = 1u;
    std::printf("== a copy from binding 0 of set A, declared with a count of 0, into set B (12533)\n");
    std::fflush(stdout);
    vkUpdateDescriptorSets(dev, 0u, nullptr, 1u, &copy);
    std::printf("  vkUpdateDescriptorSets returned\n");
    std::fflush(stdout);
    vkDestroyDescriptorPool(dev, pool, nullptr);
    vkDestroyDescriptorSetLayout(dev, from, nullptr);
    vkDestroyDescriptorSetLayout(dev, to, nullptr);
    destroy(instance, messenger, nullptr);
}
// ---- a push at set 1 of a pipeline layout with one set (VUID-vkCmdPushDescriptorSet-set-00364), with a dispatch after
// it or without one, run. make.py runs each case in processes of its own: the title before the push, each message as
// the layer raises it, a line once the command buffer is recorded, one once it is submitted, and one once it has run,
// so that a process that dies shows where.
namespace {
void PushAtSetOne(bool letThrough, bool dispatch)
{
    auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME); });
    if (letThrough) kit->gpu.stop = FRG::Test::StopReportedCalls();
    const VkDevice dev = kit->gpu.device.Handle();
    const VkInstance instance = kit->gpu.instance.Handle();
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    REQUIRE((create && destroy));
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
    mci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mci.pfnUserCallback = PrintAtOnce;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    REQUIRE(create(instance, &mci, nullptr, &messenger) == VK_SUCCESS);
    const auto cmdPush = reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(vkGetDeviceProcAddr(dev, "vkCmdPushDescriptorSetKHR"));
    REQUIRE(cmdPush);
    Buffer out = FRG::Test::MakeBuffer(*kit, 8192u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)},
                                                   VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    REQUIRE(layout != VK_NULL_HANDLE);
    const FRG::Test::RawCompute compute(dev, FRG::Test::k_fill_comp, layout);
    std::printf("== a push at set 1 of a pipeline layout with one set, %s (%s)\n",
                dispatch ? "then a dispatch" : "and no dispatch", letThrough ? "let through: the tests' stopping messenger removed" : "under the tests' stopping messenger");
    std::fflush(stdout);
    auto cb = kit->pool->AllocatePrimary();
    REQUIRE(cb);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(*cb, &bi);
    vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
    const VkDescriptorBufferInfo info{out.Handle(), 0u, 1024u};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstBinding = 0u; w.descriptorCount = 1u; w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &info;
    cmdPush(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 1u, 1u, &w);
    if (dispatch)
        vkCmdDispatch(*cb, 4u, 1u, 1u);
    vkEndCommandBuffer(*cb);
    std::printf("  recorded\n");
    std::fflush(stdout);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u; si.pCommandBuffers = &*cb;
    const VkResult r = vkQueueSubmit(kit->gpu.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE);
    std::printf("  submitted\n");
    std::fflush(stdout);
    vkQueueWaitIdle(kit->gpu.device.GraphicsQueue().Handle());
    std::printf("  vkQueueSubmit returned %d; the queue is idle\n", int(r));
    std::fflush(stdout);
    vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    destroy(instance, messenger, nullptr);
}
} // namespace
TEST_CASE("Lesson 32 push at set 1")
{
    FRG_REQUIRE_GPU();
    PushAtSetOne(false, true);
}
TEST_CASE("Lesson 32 push at set 1 let through")
{
    FRG_REQUIRE_GPU();
    PushAtSetOne(true, true);
}
TEST_CASE("Lesson 32 push at set 1 no dispatch let through")
{
    FRG_REQUIRE_GPU();
    PushAtSetOne(true, false);
}
