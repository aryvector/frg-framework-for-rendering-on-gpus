// Lesson 31's measurements on the course's GPU, built with cl by make.py, the maintainers' script, against the reference
// engine (neither is in your copy); make.out is its output. What vkUpdateDescriptorSets
// and the validation layer do with writes that are wrong, a write that runs on into the next binding, a set written
// after it was recorded or while the GPU uses it, an image written with the wrong layout, a misaligned buffer offset,
// and a sampler written over an immutable one.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32
#include <windows.h>   // AddVectoredExceptionHandler, GetModuleHandleExA: where a run died
#else
#include <dlfcn.h>
#include <signal.h>
#include <ucontext.h>
#endif
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <Shaders/ShaderModule.hpp>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;

namespace {
std::shared_ptr<MemorySink> gSink;

// A validation message as one line: its VUID (or UNASSIGNED id) with the call it was raised in. The layer names the
// VUID in brackets, or (1.4.357's layers) only in the specification link that ends its message, closed by ")"; the call
// follows "| " in the older messages and starts the newer ones ("vkUpdateDescriptorSets(): ..."). A message that names
// neither id is empty here, unless whole is set (a message from the layer): then its first words stand in for the id,
// so that a message is never counted as "nothing".
std::string Brief(const std::string& m, bool whole = false)
{
    const auto v = m.find("VUID"), u = m.find("UNASSIGNED");
    const auto at = v != std::string::npos ? v : u;
    if (at == std::string::npos && !whole) return {};
    std::string line;
    if (at != std::string::npos) line = m.substr(at, m.find_first_of(" ])\n", at) - at);
    else {
        line = "(no id) " + m.substr(0, 100);
        for (char& ch : line) if (ch == '\n' || ch == '\r') ch = ' ';
    }
    std::string call;
    if (const auto bar = m.find("| vk"); bar != std::string::npos) call = m.substr(bar + 2, m.find("()", bar) - (bar + 2));
    else if (const auto open = m.find("(): "); open != std::string::npos) {
        size_t start = open;
        while (start > 0 && (std::isalnum(static_cast<unsigned char>(m[start - 1])) || m[start - 1] == '_')) --start;
        if (m.compare(start, 2, "vk") == 0) call = m.substr(start, open - start);
    }
    if (!call.empty()) line += " (" + call + ")";
    return line;
}
// The validation messages since the last call.
void Messages()
{
    bool any = false;
    for (const auto& r : gSink->Records()) {
        const std::string line = Brief(r.message, r.category == "Validation");
        if (line.empty()) continue;
        any = true;
        std::printf("  validation: %s\n", line.c_str());
    }
    if (!any) std::printf("  validation: nothing\n");
    gSink->Clear();
}
void Report(const char* title)
{
    std::printf("== %s\n", title);
    Messages();
}
VkDescriptorSetLayout RawLayout(VkDevice d, const std::vector<VkDescriptorSetLayoutBinding>& bindings)
{
    VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    ci.bindingCount = uint32_t(bindings.size()); ci.pBindings = bindings.data();
    VkDescriptorSetLayout l = VK_NULL_HANDLE;
    REQUIRE(vkCreateDescriptorSetLayout(d, &ci, nullptr, &l) == VK_SUCCESS);
    return l;
}
VkDescriptorSetLayoutBinding B(uint32_t n, VkDescriptorType t, uint32_t count = 1u, const VkSampler* immutable = nullptr)
{
    return VkDescriptorSetLayoutBinding{n, t, count, VK_SHADER_STAGE_COMPUTE_BIT, immutable};
}
struct RawPool final
{
    VkDevice d; VkDescriptorPool pool{VK_NULL_HANDLE};
    explicit RawPool(VkDevice dev) : d(dev)
    {
        const VkDescriptorPoolSize sizes[] = {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 64u}, {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 64u},
                                              {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64u}};
        VkDescriptorPoolCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        ci.maxSets = 32u; ci.poolSizeCount = 3u; ci.pPoolSizes = sizes;
        REQUIRE(vkCreateDescriptorPool(d, &ci, nullptr, &pool) == VK_SUCCESS);
    }
    ~RawPool() { vkDestroyDescriptorPool(d, pool, nullptr); }
    VkDescriptorSet Allocate(VkDescriptorSetLayout layout) const
    {
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pool; ai.descriptorSetCount = 1u; ai.pSetLayouts = &layout;
        VkDescriptorSet s = VK_NULL_HANDLE;
        REQUIRE(vkAllocateDescriptorSets(d, &ai, &s) == VK_SUCCESS);
        return s;
    }
};
VkWriteDescriptorSet BufferWrite(VkDescriptorSet set, uint32_t binding, VkDescriptorType type, uint32_t count,
                                 const VkDescriptorBufferInfo* infos, uint32_t element = 0u)
{
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = set; w.dstBinding = binding; w.dstArrayElement = element; w.descriptorCount = count;
    w.descriptorType = type; w.pBufferInfo = infos;
    return w;
}
bool Filled(const Buffer& b, uint32_t first = 0u)
{
    const auto v = FRG::Test::Words(b, first + 256u);
    for (uint32_t i = 0; i < 256u; ++i) if (v[first + i] != i * 7u + 1u) return false;
    return true;
}

// The validation layer reports a call and then passes it on to the driver, unless a messenger's callback returns VK_TRUE
// (which the specification reserves for layer development): then the layer stops the call there. A write the layer
// reports and passes on is undefined behaviour, and a process sometimes died in one (the "let through" and "every layer
// off" measurements, run by make.py), which would end this process and every measurement after it. So in "Lesson 31
// measurements" every vkUpdateDescriptorSets the layer reports an error for is stopped in the layer; every other call
// goes on as usual.
// gPrintNow (the cases make.py runs in processes of their own): each message is also printed the moment the layer raises
// it, so that one raised before a crash in the same call is seen. gStop: the reported update is stopped in the layer.
bool gPrintNow = false, gStop = true;
VkResult gSubmitted = VK_SUCCESS;   // the last submission of sampleOnce
VKAPI_ATTR VkBool32 VKAPI_CALL StopReportedUpdates(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                                   VkDebugUtilsMessageTypeFlagsEXT,
                                                   const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!data || !data->pMessage) return VK_FALSE;
    if (gPrintNow)
        if (const std::string line = Brief(data->pMessage, true); !line.empty()) { std::printf("  validation: %s\n", line.c_str()); std::fflush(stdout); }
    const bool error = (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) != 0;
    return gStop && error && std::strstr(data->pMessage, "vkUpdateDescriptorSets()") ? VK_TRUE : VK_FALSE;
}
struct UpdateStopper final
{
    VkInstance instance;
    VkDebugUtilsMessengerEXT messenger{VK_NULL_HANDLE};
    explicit UpdateStopper(VkInstance i, bool required = true) : instance(i)
    {
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        if (!required && create == nullptr) return;   // every layer turned off: nothing to stop
        REQUIRE(create != nullptr);   // the measurements are of the validation layer: it must be there
        VkDebugUtilsMessengerCreateInfoEXT ci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        ci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        ci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        ci.pfnUserCallback = StopReportedUpdates;
        REQUIRE(create(instance, &ci, nullptr, &messenger) == VK_SUCCESS);
    }
    ~UpdateStopper()
    {
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (destroy && messenger != VK_NULL_HANDLE) destroy(instance, messenger, nullptr);
    }
};
} // namespace

TEST_CASE("Lesson 31 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    auto kit = FRG::Test::MakeKit();
    const UpdateStopper stopper(kit->gpu.instance.Handle());
    const VkDevice dev = kit->gpu.device.Handle();
    const VkPhysicalDeviceLimits& l = kit->gpu.device.Properties().limits;
    std::printf("== the course's GPU: %s, buffer descriptor limits\n", kit->gpu.device.Properties().deviceName);
    std::printf("  minUniformBufferOffsetAlignment %llu, minStorageBufferOffsetAlignment %llu\n",
                (unsigned long long)l.minUniformBufferOffsetAlignment, (unsigned long long)l.minStorageBufferOffsetAlignment);
    std::printf("  maxUniformBufferRange %u, maxStorageBufferRange %u\n", l.maxUniformBufferRange, l.maxStorageBufferRange);
    {
        // Which validation layer says what follows (the page names it beside the layer's words), as Lesson 26 prints it.
        uint32_t layerCount = 0u;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> found(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, found.data());
        for (const VkLayerProperties& layer : found)
            if (std::string(layer.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("== the validation layer: %s %u.%u.%u\n", layer.layerName, VK_API_VERSION_MAJOR(layer.specVersion),
                            VK_API_VERSION_MINOR(layer.specVersion), VK_API_VERSION_PATCH(layer.specVersion));
    }
    gSink->Clear();

    const RawPool pool(dev);
    Buffer out = FRG::Test::MakeBuffer(*kit, 4096u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                  MemoryUsage::HostCached);
    const VkDescriptorBufferInfo whole{out.Handle(), 0u, VK_WHOLE_SIZE};

    // ---- writes that are wrong: a binding the layout lacks, the wrong type, past the end of the last binding
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        const VkDescriptorSet set = pool.Allocate(layout);
        VkWriteDescriptorSet w = BufferWrite(set, 3u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, &whole);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        Report("a write to binding 3 of a set layout with only binding 0");
        w = BufferWrite(set, 0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, &whole);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        Report("a uniform-buffer write to a storage-buffer binding");
        const VkDescriptorBufferInfo two[2] = {whole, whole};
        w = BufferWrite(set, 0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u, two);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        Report("two descriptors written to binding 0, which holds one, with no binding after it");
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- a write that runs on into the next binding: of the same type, and of another type
    {
        const VkDescriptorSetLayout same = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
                                                           B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        const VkDescriptorSet set = pool.Allocate(same);
        std::memset(out.MappedData(), 0, 4096u);
        const VkDescriptorBufferInfo two[2] = {{out.Handle(), 0u, 1024u}, {out.Handle(), 2048u, 1024u}};
        VkWriteDescriptorSet w = BufferWrite(set, 0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u, two);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        Report("one write of two descriptors at binding 0, binding 1 of the same type after it");
        // fill2.comp writes the same words through binding 0 and binding 1: both filled means the one write reached both
        static const char* kFill2 =
            "#version 450\n"
            "layout(local_size_x = 64) in;\n"
            "layout(set = 0, binding = 0) buffer A { uint v[]; } a;\n"
            "layout(set = 0, binding = 1) buffer B { uint v[]; } b;\n"
            "void main() { const uint i = gl_GlobalInvocationID.x; a.v[i] = i * 7u + 1u; b.v[i] = i * 7u + 1u; }\n";
        auto code = CompileGlsl(kFill2, ShaderStage::Compute, "fill2.comp");
        REQUIRE(code);
        {
            const FRG::Test::RawCompute compute(dev, code->spirv, same);
            compute.Dispatch(*kit, set, 4u);
        }
        std::printf("  fill2.comp: words 0-255 %s, words 512-767 %s\n",
                    Filled(out, 0u) ? "filled" : "not filled", Filled(out, 512u) ? "filled" : "not filled");
        gSink->Clear();
        const VkDescriptorSetLayout mixed = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
                                                            B(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
        const VkDescriptorSet set2 = pool.Allocate(mixed);
        w = BufferWrite(set2, 0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u, two);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        Report("the same write, binding 1 a uniform buffer");
        vkDestroyDescriptorSetLayout(dev, same, nullptr);
        vkDestroyDescriptorSetLayout(dev, mixed, nullptr);
    }
    // ---- a misaligned storage-buffer offset
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        const VkDescriptorSet set = pool.Allocate(layout);
        const VkDeviceSize odd = l.minStorageBufferOffsetAlignment > 1u ? l.minStorageBufferOffsetAlignment / 2u : 0u;
        const VkDescriptorBufferInfo info{out.Handle(), odd, 1024u};
        VkWriteDescriptorSet w = BufferWrite(set, 0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, &info);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        char t[200];
        std::snprintf(t, sizeof t, "a storage-buffer write at offset %llu", (unsigned long long)odd);
        Report(t);
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- a set written again after a command buffer recorded it, and then submitted
    {
        const VkDescriptorSetLayout layout = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        const VkDescriptorSet set = pool.Allocate(layout);
        VkWriteDescriptorSet w = BufferWrite(set, 0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, &whole);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        const FRG::Test::RawCompute compute(dev, FRG::Test::k_fill_comp, layout);
        auto cb = kit->pool->AllocatePrimary();
        REQUIRE(cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(*cb, &bi);
        vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
        vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(*cb, 4u, 1u, 1u);
        vkEndCommandBuffer(*cb);
        gSink->Clear();
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        Report("the set written again after the command buffer was recorded");
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u; si.pCommandBuffers = &*cb;
        const VkResult r = vkQueueSubmit(kit->gpu.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(kit->gpu.device.GraphicsQueue().Handle());
        char t[200];
        std::snprintf(t, sizeof t, "that command buffer submitted: vkQueueSubmit returned %d", int(r));
        Report(t);
        // the same, recorded again, submitted, and the set written while the GPU may still be running it
        vkResetCommandBuffer(*cb, 0u);
        vkBeginCommandBuffer(*cb, &bi);
        vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
        vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(*cb, 4u, 1u, 1u);
        vkEndCommandBuffer(*cb);
        gSink->Clear();
        REQUIRE(vkQueueSubmit(kit->gpu.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE) == VK_SUCCESS);
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        vkQueueWaitIdle(kit->gpu.device.GraphicsQueue().Handle());
        Report("recorded again, submitted, and the set written before waiting");
        vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    }
    // ---- an image: written with the layout it is in, and with another one; and a sampler over an immutable one
    {
        auto texture = ImageBuilder().SetExtent(2u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                           .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(kit->gpu.device, *kit->allocator);
        REQUIRE(texture);
        Buffer staging = FRG::Test::MakeBuffer(*kit, 8u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        const uint32_t texels[2] = {0xFF000000u, 0xFFFFFFFFu};   // black, white
        std::memcpy(staging.MappedData(), texels, 8u);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, texture->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkBufferImageCopy c{};
            c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            c.imageExtent = {2u, 1u, 1u};
            vkCmdCopyBufferToImage(cb, staging.Handle(), texture->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &c);
            TransitionImage(cb, texture->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        auto nearest = SamplerBuilder().SetFilter(Filter::Nearest).SetAddressMode(AddressMode::ClampToEdge).Build(kit->gpu.device);
        auto linear = SamplerBuilder().SetFilter(Filter::Linear).SetAddressMode(AddressMode::ClampToEdge).Build(kit->gpu.device);
        REQUIRE((nearest && linear));
        Buffer result = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        const VkDescriptorBufferInfo resultInfo{result.Handle(), 0u, VK_WHOLE_SIZE};
        // sample.comp reads binding 0 at u = 0.5, between the two texels, and writes the red it got to binding 1
        auto sampleOnce = [&](VkDescriptorSetLayout layout, VkSampler sampler, VkImageLayout written) {
            const VkDescriptorSet set = pool.Allocate(layout);
            const VkDescriptorImageInfo image{sampler, texture->View(), written};
            VkWriteDescriptorSet w[2]{};
            w[0] = BufferWrite(set, 1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, &resultInfo);
            w[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[1].dstSet = set; w[1].dstBinding = 0u; w[1].descriptorCount = 1u;
            w[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[1].pImageInfo = &image;
            vkUpdateDescriptorSets(dev, 2u, w, 0u, nullptr);
            const FRG::Test::RawCompute compute(dev, FRG::Test::k_sample_comp, layout);
            // recorded and submitted by hand, so that a validation message is reported here rather than failing the run
            auto cb = kit->pool->AllocatePrimary();
            REQUIRE(cb);
            VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            vkBeginCommandBuffer(*cb, &bi);
            vkCmdBindPipeline(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 1u, &set, 0u, nullptr);
            vkCmdDispatch(*cb, 1u, 1u, 1u);
            RecordHostReadBarrier(*cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
            vkEndCommandBuffer(*cb);
            VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            si.commandBufferCount = 1u; si.pCommandBuffers = &*cb;
            // -1 in the result first, so that a shader that did not run cannot show the last case's red (lavapipe's
            // host-visible memory is coherent: no flush is needed here)
            const float unset = -1.f;
            std::memcpy(result.MappedData(), &unset, 4u);
            gSubmitted = vkQueueSubmit(kit->gpu.device.GraphicsQueue().Handle(), 1u, &si, VK_NULL_HANDLE);
            vkQueueWaitIdle(kit->gpu.device.GraphicsQueue().Handle());
            float v = -1.f;
            std::memcpy(&v, result.MappedData(), 4u);
            return v;
        };
        const VkDescriptorSetLayout plain = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER),
                                                            B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        gSink->Clear();
        float v = sampleOnce(plain, linear->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        char t[200];
        std::snprintf(t, sizeof t, "sample.comp, a linear sampler written, the image's own layout: submitted (%d), red %.3f", int(gSubmitted), double(v));
        Report(t);
        v = sampleOnce(plain, linear->Handle(), VK_IMAGE_LAYOUT_GENERAL);
        std::snprintf(t, sizeof t, "the same, the write naming GENERAL, the image SHADER_READ_ONLY_OPTIMAL: submitted (%d), red %.3f", int(gSubmitted), double(v));
        Report(t);
        const VkSampler fixed = nearest->Handle();
        const VkDescriptorSetLayout immutable = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, &fixed),
                                                                B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        v = sampleOnce(immutable, linear->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        std::snprintf(t, sizeof t, "an immutable nearest sampler in the set layout, a linear one written: red %.3f", double(v));
        Report(t);
        vkDestroyDescriptorSetLayout(dev, plain, nullptr);
        vkDestroyDescriptorSetLayout(dev, immutable, nullptr);
    }
    // ---- a write that runs on past the next binding too: three descriptors where bindings 0 and 1 hold one each
    {
        const VkDescriptorSetLayout same = RawLayout(dev, {B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
                                                           B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)});
        const VkDescriptorSet set = pool.Allocate(same);
        const VkDescriptorBufferInfo three[3] = {whole, whole, whole};
        VkWriteDescriptorSet w = BufferWrite(set, 0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3u, three);
        gSink->Clear();
        vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
        Report("three descriptors at binding 0, binding 1 of one after it, nothing after that");
        vkDestroyDescriptorSetLayout(dev, same, nullptr);
    }
}

// ---- writes to a binding with no descriptors (Step 3), and one write the layer reports let through to the driver.
// make.py runs each case in a process of its own, because the call may not return: once with the validation layer and
// once with every layer turned off. The title is printed before the call, each message as the layer raises it, and a
// line after the call says it returned. `stop`: the layer stops the call once it has reported it, as in the main run
// (both this program's messenger and the kit's say so); without it, neither messenger stops it.
// An access violation names the module (the .dll or .exe) whose instruction faulted, before the test framework reports
// the crash: this is how make.py says where a run died.
#ifndef _WIN32
static struct sigaction gBefore;   // the test framework's own handler, which reports the crash
static void NameTheFault(int, siginfo_t*, void* context)
{
#if defined(__x86_64__)
    void* at = reinterpret_cast<void*>(static_cast<ucontext_t*>(context)->uc_mcontext.gregs[REG_RIP]);
#else
    void* at = reinterpret_cast<void*>(static_cast<ucontext_t*>(context)->uc_mcontext.pc);
#endif
    Dl_info module{};
    const char* path = dladdr(at, &module) && module.dli_fname ? module.dli_fname : "a module the system did not name";
    const char* slash = std::strrchr(path, '/');
    std::printf("  access violation, in %s\n", slash ? slash + 1 : path);
    std::fflush(stdout);
    sigaction(SIGSEGV, &gBefore, nullptr);   // the instruction runs again and the framework reports the crash
}
#else
static LONG CALLBACK NameTheFault(EXCEPTION_POINTERS* e)
{
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) return EXCEPTION_CONTINUE_SEARCH;
    HMODULE module = nullptr;
    char path[MAX_PATH] = "a module Windows did not name";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<LPCSTR>(e->ExceptionRecord->ExceptionAddress), &module))
        GetModuleFileNameA(module, path, MAX_PATH);
    const char* slash = std::strrchr(path, '\\');
    std::printf("  access violation, in %s\n", slash ? slash + 1 : path);
    std::fflush(stdout);
    return EXCEPTION_CONTINUE_SEARCH;   // the test framework then reports the crash, and the process ends
}
#endif
static void WriteInto(const std::vector<VkDescriptorSetLayoutBinding>& bindings, uint32_t binding, const char* title,
                      bool stop = true, uint32_t count = 1u)
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
#ifdef _WIN32
    static const PVOID handler = AddVectoredExceptionHandler(1u, NameTheFault);
    (void)handler;
#else
    struct sigaction name{};
    name.sa_sigaction = NameTheFault;
    name.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &name, &gBefore);
#endif
    gPrintNow = true;
    gStop = stop;
    // Let through: the tests' own messenger (GpuDevice.hpp's StopReportedCalls, in every kit) stops every call the layer
    // reports, so it is removed here, and the layer passes the reported write on to the driver. Without this line, the
    // 13 November run with layer 1.4.357 showed every "let through" call returning: it had been stopped in the layer.
    if (!stop) kit->gpu.stop = FRG::Test::StopReportedCalls();
    const UpdateStopper stopper(kit->gpu.instance.Handle(), false);
    const VkDevice dev = kit->gpu.device.Handle();
    const RawPool pool(dev);
    Buffer out = FRG::Test::MakeBuffer(*kit, 4096u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    const VkDescriptorBufferInfo whole{out.Handle(), 0u, VK_WHOLE_SIZE};
    const VkDescriptorSetLayout layout = RawLayout(dev, bindings);
    const VkDescriptorSet set = pool.Allocate(layout);
    const std::vector<VkDescriptorBufferInfo> infos(count, whole);
    const VkWriteDescriptorSet w = BufferWrite(set, binding, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, count, infos.data());
    std::printf("== %s\n", title);
    std::fflush(stdout);
    vkUpdateDescriptorSets(dev, 1u, &w, 0u, nullptr);
    std::printf("  vkUpdateDescriptorSets returned\n");
    std::fflush(stdout);
    vkDestroyDescriptorSetLayout(dev, layout, nullptr);
}
TEST_CASE("Lesson 31 no descriptors: skipped")
{
    WriteInto({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER), B(2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)}, 1u,
              "a write to binding 1 of a set layout of bindings 0 and 2 (00316)");
}
TEST_CASE("Lesson 31 no descriptors: count 0 then 2")
{
    WriteInto({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER), B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0u),
               B(2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)}, 1u,
              "a write to binding 1 of count 0, binding 2 after it (00316)");
}
TEST_CASE("Lesson 31 no descriptors: count 0 last")
{
    WriteInto({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER), B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0u)}, 1u,
              "a write to binding 1 of count 0, the last binding (00316)");
}
TEST_CASE("Lesson 31 no descriptors: no bindings")
{
    WriteInto({}, 0u, "a write to binding 0 of a set layout of no bindings (10009)");
}
TEST_CASE("Lesson 31 let through: past the last binding")
{
    WriteInto({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)}, 3u, "Step 3's write to binding 3, let through", false);
}
TEST_CASE("Lesson 31 let through: count 0 then 2")
{
    WriteInto({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER), B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0u),
               B(2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)}, 1u, "the write to binding 1 of count 0, let through", false);
}
TEST_CASE("Lesson 31 let through: a uniform buffer after")
{
    WriteInto({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER), B(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)}, 0u,
              "Step 4's write of two at binding 0, binding 1 a uniform buffer, let through", false, 2u);
}
