// Lesson 32's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 32 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src). The byhand_ traces check the By-hand answers and the further cases. The GPU
// traces run on the course's GPU (lavapipe), through FRG's own Instance and Device, with the validation layer on and
// FRG's own messenger, which logs what the layer reports, counts it, and lets the call go on (an app's messenger).
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Descriptors/DescriptorCommands.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Core;
using namespace FRG::Descriptors;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

static bool Has(const std::vector<std::string>& m, const char* text)
{
    for (const auto& s : m) if (s.find(text) != std::string::npos) return true;
    return false;
}
static bool Is(const std::vector<std::string>& m, const char* text) { return m.size() == 1u && m[0] == text; }

// ---- the course's GPU, as Lesson 10 makes a device, with an allocator and a command pool (Lesson 15)
struct Gpu
{
    Instance instance;   // first: destroyed last
    Device   device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    ~Gpu() { pool.reset(); allocator.reset(); }
};
static std::unique_ptr<Gpu> MakeGpu(bool push)
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 32 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (push) builder.AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Gpu> gpu(new Gpu{std::move(instance).Value(), std::move(device).Value(), std::nullopt, std::nullopt});
    auto allocator = AllocatorBuilder().Build(gpu->device);
    if (!allocator) { std::printf("no allocator\n"); std::exit(2); }
    gpu->allocator.emplace(std::move(allocator).Value());
    CommandPoolDesc desc;
    desc.queueFamily = gpu->device.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(gpu->device, desc);
    if (!pool) { std::printf("no command pool\n"); std::exit(2); }
    gpu->pool.emplace(std::move(pool).Value());
    return gpu;
}
static Gpu& PushGpu() { static std::unique_ptr<Gpu> g = MakeGpu(true); return *g; }
static Buffer ZeroBuffer(Gpu& gpu, VkDeviceSize bytes)
{
    auto b = BufferBuilder().SetSize(bytes).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostCached)
                 .Build(gpu.device, *gpu.allocator);
    if (!b) { std::printf("no buffer\n"); std::exit(2); }
    std::memset(b->MappedData(), 0, size_t(bytes));
    return std::move(b).Value();
}
// fill.comp, as the tests have it (frg/tests/RawCompute.hpp, compiled with glslangValidator -V --target-env vulkan1.3):
//   layout(local_size_x = 64) in;  layout(set = 0, binding = 0) buffer Out { uint v[]; } outBuf;
//   void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * 7u + 1u; }
static constexpr uint32_t k_fill_comp[] = {
    0x07230203u, 0x00010600u, 0x0008000bu, 0x00000020u, 0x00000000u, 0x00020011u, 0x00000001u, 0x0006000bu,
    0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu, 0x00000000u, 0x00000001u,
    0x0007000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000bu, 0x00000013u, 0x00060010u,
    0x00000004u, 0x00000011u, 0x00000040u, 0x00000001u, 0x00000001u, 0x00030003u, 0x00000002u, 0x000001c2u,
    0x00040005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x00030005u, 0x00000008u, 0x00000069u, 0x00080005u,
    0x0000000bu, 0x475f6c67u, 0x61626f6cu, 0x766e496cu, 0x7461636fu, 0x496e6f69u, 0x00000044u, 0x00030005u,
    0x00000011u, 0x0074754fu, 0x00040006u, 0x00000011u, 0x00000000u, 0x00000076u, 0x00040005u, 0x00000013u,
    0x4274756fu, 0x00006675u, 0x00040047u, 0x0000000bu, 0x0000000bu, 0x0000001cu, 0x00040047u, 0x00000010u,
    0x00000006u, 0x00000004u, 0x00030047u, 0x00000011u, 0x00000002u, 0x00050048u, 0x00000011u, 0x00000000u,
    0x00000023u, 0x00000000u, 0x00040047u, 0x00000013u, 0x00000021u, 0x00000000u, 0x00040047u, 0x00000013u,
    0x00000022u, 0x00000000u, 0x00020013u, 0x00000002u, 0x00030021u, 0x00000003u, 0x00000002u, 0x00040015u,
    0x00000006u, 0x00000020u, 0x00000000u, 0x00040020u, 0x00000007u, 0x00000007u, 0x00000006u, 0x00040017u,
    0x00000009u, 0x00000006u, 0x00000003u, 0x00040020u, 0x0000000au, 0x00000001u, 0x00000009u, 0x0004003bu,
    0x0000000au, 0x0000000bu, 0x00000001u, 0x0004002bu, 0x00000006u, 0x0000000cu, 0x00000000u, 0x00040020u,
    0x0000000du, 0x00000001u, 0x00000006u, 0x0003001du, 0x00000010u, 0x00000006u, 0x0003001eu, 0x00000011u,
    0x00000010u, 0x00040020u, 0x00000012u, 0x0000000cu, 0x00000011u, 0x0004003bu, 0x00000012u, 0x00000013u,
    0x0000000cu, 0x00040015u, 0x00000014u, 0x00000020u, 0x00000001u, 0x0004002bu, 0x00000014u, 0x00000015u,
    0x00000000u, 0x0004002bu, 0x00000006u, 0x00000018u, 0x00000007u, 0x0004002bu, 0x00000006u, 0x0000001au,
    0x00000001u, 0x00040020u, 0x0000001cu, 0x0000000cu, 0x00000006u, 0x0004002bu, 0x00000006u, 0x0000001eu,
    0x00000040u, 0x0006002cu, 0x00000009u, 0x0000001fu, 0x0000001eu, 0x0000001au, 0x0000001au, 0x00050036u,
    0x00000002u, 0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000005u, 0x0004003bu, 0x00000007u,
    0x00000008u, 0x00000007u, 0x00050041u, 0x0000000du, 0x0000000eu, 0x0000000bu, 0x0000000cu, 0x0004003du,
    0x00000006u, 0x0000000fu, 0x0000000eu, 0x0003003eu, 0x00000008u, 0x0000000fu, 0x0004003du, 0x00000006u,
    0x00000016u, 0x00000008u, 0x0004003du, 0x00000006u, 0x00000017u, 0x00000008u, 0x00050084u, 0x00000006u,
    0x00000019u, 0x00000017u, 0x00000018u, 0x00050080u, 0x00000006u, 0x0000001bu, 0x00000019u, 0x0000001au,
    0x00060041u, 0x0000001cu, 0x0000001du, 0x00000013u, 0x00000015u, 0x00000016u, 0x0003003eu, 0x0000001du,
    0x0000001bu, 0x000100fdu, 0x00010038u,
};
// A compute pipeline of fill.comp over the given set layouts, made with plain Vulkan as the tests' RawCompute does.
struct Fill
{
    VkDevice device{VK_NULL_HANDLE};
    VkPipelineLayout layout{VK_NULL_HANDLE};
    VkPipeline pipeline{VK_NULL_HANDLE};
    Fill(VkDevice d, const std::vector<VkDescriptorSetLayout>& setLayouts) : device(d)
    {
        VkShaderModuleCreateInfo mi{};
        mi.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; mi.codeSize = sizeof k_fill_comp; mi.pCode = k_fill_comp;
        VkShaderModule module = VK_NULL_HANDLE;
        if (vkCreateShaderModule(d, &mi, nullptr, &module) != VK_SUCCESS) std::exit(2);
        VkPipelineLayoutCreateInfo li{};
        li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO; li.setLayoutCount = uint32_t(setLayouts.size()); li.pSetLayouts = setLayouts.data();
        if (vkCreatePipelineLayout(d, &li, nullptr, &layout) != VK_SUCCESS) std::exit(2);
        VkComputePipelineCreateInfo ci{};
        ci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO; ci.layout = layout;
        ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        ci.stage.module = module; ci.stage.pName = "main";
        const VkResult r = vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
        vkDestroyShaderModule(d, module, nullptr);
        if (r != VK_SUCCESS) std::exit(2);
    }
    ~Fill() { vkDestroyPipeline(device, pipeline, nullptr); vkDestroyPipelineLayout(device, layout, nullptr); }
};
// fill.comp's 256 words (4 groups of 64), from word `first` of the buffer: i * 7 + 1 for the i-th
static bool Filled(const Buffer& b, uint32_t first)
{
    const uint32_t* v = static_cast<const uint32_t*>(b.MappedData());
    for (uint32_t i = 0; i < 256u; ++i) if (v[first + i] != i * 7u + 1u) return false;
    return true;
}
static bool Zero(const Buffer& b, uint32_t first)
{
    const uint32_t* v = static_cast<const uint32_t*>(b.MappedData());
    for (uint32_t i = 0; i < 256u; ++i) if (v[first + i] != 0u) return false;
    return true;
}
static std::vector<DescriptorBinding> Bindings(std::initializer_list<DescriptorBinding> b) { return b; }
static DescriptorBinding B(uint32_t n, VkDescriptorType t, uint32_t count = 1u)
{
    DescriptorBinding b;
    b.binding = n; b.type = t; b.count = count; b.stages = VK_SHADER_STAGE_COMPUTE_BIT;
    return b;
}

// =====================================================================================================================
// Step 10
TRACE(step10)
{
    DescriptorSetLayoutBuilder b;
    b.AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT)       // binding 0: 1 dynamic uniform buffer
     .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT, 3u)   // binding 1: 3 dynamic storage buffers
     .AddBinding(2u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u);  // binding 2: 8 image samplers
    bool dynamic = IsDynamicBuffer(b.Desc().bindings[1].type);   // dynamic: true
    CHECK(dynamic);
    WRONG("only_uniform", !dynamic);
    uint32_t offsets = CountDynamicOffsets(b.Desc().bindings);   // offsets: 4, one per dynamic element
    CHECK(offsets == 4u);
    WRONG("count_per_binding", offsets == 2u);
    WRONG("only_uniform", offsets == 1u);
    VkDeviceSize stride = DynamicStride(64u, 256u);              // stride: 256, a 64-byte slice rounded up to 256
    CHECK(stride == 256u);
    WRONG("stride_down", stride == 0u);
}
TRACE(byhand_step10)
{
    CHECK(IsDynamicBuffer(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC));
    CHECK(!IsDynamicBuffer(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) && !IsDynamicBuffer(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER));
    CHECK(!IsDynamicBuffer(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER));
    CHECK(CountDynamicOffsets({}) == 0u);
    CHECK(CountDynamicOffsets(Bindings({B(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER), B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)})) == 0u);
    CHECK(DynamicStride(256u, 256u) == 256u && DynamicStride(257u, 256u) == 512u && DynamicStride(0u, 256u) == 0u);
    CHECK(DynamicStride(1024u, 256u) == 1024u && DynamicStride(64u, 16u) == 64u);   // Step 4's strides
    CHECK(DynamicStride(100u, 1u) == 100u);
    CHECK(DynamicStride(100u, 0u) == 100u);
    WRONG("stride_zero_masked", DynamicStride(100u, 0u) == 0u);
    WRONG("stride_zero_masked", DynamicStride(100u, 1u) == 100u);
    WRONG("stride_down", DynamicStride(257u, 256u) == 256u);
}

// =====================================================================================================================
// Step 11
TRACE(step11)
{
    DescriptorSetLayoutBuilder b;
    b.AddBinding(5u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT, 2u)   // first: binding 5, 2 elements
     .AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT);      // second: binding 0
    VkPhysicalDeviceLimits limits{};                     // every limit 0
    limits.minUniformBufferOffsetAlignment = 256u;       // a dynamic uniform buffer's offsets: multiples of 256
    limits.minStorageBufferOffsetAlignment = 64u;        // a dynamic storage buffer's: multiples of 64
    const uint32_t byNumber[] = {256u, 64u, 128u};
    std::vector<std::string> fine = ValidateDynamicOffsets(b.Desc().bindings, byNumber, limits);
                                    // fine: empty. 256 to binding 0; 64 and 128 to binding 5's elements 0 and 1
    CHECK(fine.empty());
    const uint32_t declared[] = {64u, 128u, 256u};
    std::vector<std::string> wrong = ValidateDynamicOffsets(b.Desc().bindings, declared, limits);
                                    // wrong: one message, "dynamic offset 0 (binding 0, element 0) is 64, not a
                                    // multiple of 256 (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)"
    CHECK(Is(wrong, "dynamic offset 0 (binding 0, element 0) is 64, not a multiple of 256 (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)"));
    WRONG("not_sorted", wrong.empty());
    WRONG("storage_for_both", wrong.empty());
}
TRACE(byhand_step11)
{
    // the tests' set layout: binding 0 a dynamic uniform buffer, binding 1 a dynamic storage buffer; 256 and 64
    const auto two = Bindings({B(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC), B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)});
    VkPhysicalDeviceLimits limits{};
    limits.minUniformBufferOffsetAlignment = 256u;
    limits.minStorageBufferOffsetAlignment = 64u;
    const uint32_t good[] = {512u, 64u}, one[] = {512u}, uniformOff[] = {64u, 64u}, storageOff[] = {256u, 32u};
    CHECK(ValidateDynamicOffsets(two, good, limits).empty());
    CHECK(Is(ValidateDynamicOffsets(two, one, limits),
             "dynamic offsets: 1 given, 2 needed, one per dynamic descriptor (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)"));
    CHECK(Is(ValidateDynamicOffsets(two, {}, limits),
             "dynamic offsets: 0 given, 2 needed, one per dynamic descriptor (VUID-vkCmdBindDescriptorSets-dynamicOffsetCount-00359)"));
    const auto u = ValidateDynamicOffsets(two, uniformOff, limits);
    CHECK(u.size() == 1u && Has(u, "01971") && !Has(u, "01972"));
    WRONG("storage_for_both", u.empty());
    CHECK(Is(ValidateDynamicOffsets(two, storageOff, limits),
             "dynamic offset 1 (binding 1, element 0) is 32, not a multiple of 64 (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01972)"));
    // an alignment of 1, or of 0, asks for nothing
    VkPhysicalDeviceLimits none{};
    const uint32_t odd[] = {7u, 13u};
    CHECK(ValidateDynamicOffsets(two, odd, none).empty());
    none.minUniformBufferOffsetAlignment = 1u; none.minStorageBufferOffsetAlignment = 1u;
    CHECK(ValidateDynamicOffsets(two, odd, none).empty());
    // the trace's set layout: binding 5 (two storage elements) declared before binding 0 (uniform)
    const auto five = Bindings({B(5u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 2u), B(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC)});
    const uint32_t third[] = {256u, 64u, 100u};
    const auto t = ValidateDynamicOffsets(five, third, limits);
    CHECK(Is(t, "dynamic offset 2 (binding 5, element 1) is 100, not a multiple of 64 (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01972)"));
    WRONG("index_per_binding", t.empty());
    const uint32_t declared[] = {64u, 128u, 256u};
    WRONG("not_sorted", ValidateDynamicOffsets(five, declared, limits).empty());
}

// =====================================================================================================================
// Step 12: one set of one dynamic storage buffer, written once with offset 0 and range 1024, bound at 2048 and 6144
TRACE(step12)
{
    Gpu& gpu = PushGpu();                                                                                          //~
    Device& device = gpu.device;                                                                                   //~
    CommandPool& pool = *gpu.pool;                                                                                 //~
    Buffer out = ZeroBuffer(gpu, 8192u);                                                                           //~
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT).Build(device); //~
    auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1u).Build(device);  //~
    if (!layout || !sets) { CHECK(false); return; }                                                                //~
    auto made = sets->Allocate(*layout);                                                                           //~
    if (!made) { CHECK(false); return; }                                                                           //~
    VkDescriptorSet set = *made;                                                                                   //~
    DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, 1024u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC).Update(device, set);  //~
    const Fill fill(device.Handle(), {layout->Handle()});                                                          //~
    const uint64_t before = ValidationErrorsOnThisThread();                                                        //~
    const uint32_t first[] = {2048u};                    // the first slice starts at byte 2048
    const uint32_t second[] = {6144u};                   // the second at byte 6144
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.pipeline);
        BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, set, first);    // recorded: set 0, at 2048
        vkCmdDispatch(cb, 4u, 1u, 1u);                                                         // recorded: 256 words
        BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, set, second);   // recorded: set 0, at 6144
        vkCmdDispatch(cb, 4u, 1u, 1u);                                                         // recorded: 256 more
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    // ran: success. out's words 512 to 767 and 1536 to 1791 hold 1, 8, 15, ...; words 0 to 255 are still 0
    CHECK(ran.HasValue() && Filled(out, 512u) && Filled(out, 1536u) && Zero(out, 0u));
    CHECK(ValidationErrorsOnThisThread() == before);
    WRONG("bind_index0", ran.HasValue() && Filled(out, 512u) && Filled(out, 1536u) && Zero(out, 0u));
}
TRACE(byhand_step12)
{
    Gpu& gpu = PushGpu();
    Device& device = gpu.device;
    Buffer out = ZeroBuffer(gpu, 8192u);
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1u).Build(device);
    if (!layout || !sets) { CHECK(false); return; }
    auto made = sets->Allocate(*layout);
    if (!made) { CHECK(false); return; }
    const VkDescriptorSet set = *made;
    DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, 1024u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC).Update(device, set);
    const Fill fill(device.Handle(), {layout->Handle()});
    const uint64_t before = ValidationErrorsOnThisThread();
    // an offset of 0: the set's own range, words 0 to 255
    const uint32_t zero[] = {0u};
    Result<void> ran = ImmediateSubmit(device, *gpu.pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.pipeline);
        BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, set, zero);
        vkCmdDispatch(cb, 4u, 1u, 1u);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    CHECK(ran.HasValue() && Filled(out, 0u) && Zero(out, 256u));
    CHECK(ValidationErrorsOnThisThread() == before);
    // the set bound at index 1 of a pipeline layout of two sets, over another set at 0: fill.comp reads set 0, so the
    // other set's buffer is filled and out is not; a version that always binds at 0 fills out instead
    Buffer decoyOut = ZeroBuffer(gpu, 1024u);
    auto decoy = sets->Allocate(*layout);
    if (!decoy) { CHECK(false); return; }
    DescriptorWriter().WriteBuffer(0u, decoyOut.Handle(), 0u, 1024u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC).Update(device, *decoy);
    std::memset(out.MappedData(), 0, 8192u);
    const Fill twoSets(device.Handle(), {layout->Handle(), layout->Handle()});
    ran = ImmediateSubmit(device, *gpu.pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, twoSets.pipeline);
        const VkDescriptorSet both[2] = {*decoy, *decoy};
        const uint32_t zeros[2] = {0u, 0u};
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, twoSets.layout, 0u, 2u, both, 2u, zeros);
        BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, twoSets.layout, 1u, set, zero);
        vkCmdDispatch(cb, 4u, 1u, 1u);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    CHECK(ran.HasValue() && Filled(decoyOut, 0u) && Zero(out, 0u));
    WRONG("bind_index0", ran.HasValue() && Zero(decoyOut, 0u) && Filled(out, 0u));
}

// =====================================================================================================================
// Step 13
TRACE(step13)
{
    Device& device = PushGpu().device;                                                    //~
    uint32_t limit = MaxPushDescriptors(device);          // limit: 32 on the course's GPU
    CHECK(limit == 32u);
    WRONG("not_chained", limit == 0u);
    DescriptorSetLayoutBuilder push;
    push.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);                // one storage buffer, flagged
    std::vector<std::string> fine = ValidatePushDescriptorLayout(push.Desc(), limit);    // fine: empty
    CHECK(fine.empty());
    WRONG("not_chained", fine.size() == 1u && Has(fine, "the set layout holds 1 descriptors, and a push set layout at most 0") && Has(fine, "00281"));
    DescriptorSetLayoutBuilder plain;
    plain.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);  // the same, not flagged
    std::vector<std::string> notPush = ValidatePushDescriptorLayout(plain.Desc(), limit);
                         // notPush: one message, "the set layout lacks
                         // VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags"
    CHECK(Is(notPush, "the set layout lacks VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR: add it with AddFlags"));
}
TRACE(byhand_step13)
{
    const VkDescriptorSetLayoutCreateFlags P = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    const VkShaderStageFlags S = VK_SHADER_STAGE_COMPUTE_BIT;
    const auto d = ValidatePushDescriptorLayout(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, S).AddFlags(P).Desc(), 32u);
    CHECK(d.size() == 1u && Has(d, "binding 0 is a dynamic buffer (VUID-VkDescriptorSetLayoutCreateInfo-flags-00280), which a push set layout cannot hold"));
    WRONG("dynamic_accepted", d.empty());
    const auto t = ValidatePushDescriptorLayout(DescriptorSetLayoutBuilder().AddBinding(2u, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, S, 16u)
                                                    .AddBinding(3u, VK_DESCRIPTOR_TYPE_MUTABLE_EXT, S).AddFlags(P).Desc(), 32u);
    CHECK(t.size() == 2u &&
          t[0] == "binding 2 is an inline uniform block (VUID-VkDescriptorSetLayoutCreateInfo-flags-02208), which a push set layout cannot hold" &&
          t[1] == "binding 3 is a mutable descriptor (VUID-VkDescriptorSetLayoutCreateInfo-flags-04591), which a push set layout cannot hold");
    const auto h = ValidatePushDescriptorLayout(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, S)
                                                    .AddFlags(P | VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT).Desc(), 32u);
    CHECK(h.size() == 1u && Has(h, "a push set layout cannot also have VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT (VUID-VkDescriptorSetLayoutCreateInfo-flags-04590)"));
    const auto f = ValidatePushDescriptorLayout(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, S)
                                                    .SetBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT)
                                                    .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, S)
                                                    .SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT).AddFlags(P).Desc(), 32u);
    CHECK(f.size() == 1u && Has(f, "binding 0 has an update-after-bind, update-unused-while-pending or variable-count flag, which a push set layout cannot have (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-flags-03003)"));
    WRONG("partially_bound_refused", f.size() == 2u);
    const auto big = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, S)
                         .AddBinding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, S, 31u).AddFlags(P);
    CHECK(ValidatePushDescriptorLayout(big.Desc(), 32u).empty());
    CHECK(Is(ValidatePushDescriptorLayout(big.Desc(), 31u),
             "the set layout holds 32 descriptors, and a push set layout at most 31 (VUID-VkDescriptorSetLayoutCreateInfo-flags-00281)"));
    // a device made without the extension: the physical device still lists it, so the limit is still 32
    auto without = MakeGpu(false);
    CHECK(MaxPushDescriptors(without->device) == 32u);
}

// =====================================================================================================================
// Step 14: a push set layout of one storage buffer; fill.comp's pipeline over it; out of 4096 bytes
TRACE(step14)
{
    Gpu& gpu = PushGpu();                                                                                          //~
    Device& device = gpu.device;                                                                                   //~
    CommandPool& pool = *gpu.pool;                                                                                 //~
    Buffer out = ZeroBuffer(gpu, 4096u);                                                                           //~
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)  //~
                      .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR).Build(device);           //~
    if (!layout) { CHECK(false); return; }                                                                         //~
    const Fill fill(device.Handle(), {layout->Handle()});                                                          //~
    const uint64_t before = ValidationErrorsOnThisThread();                                                        //~
    DescriptorWriter writer;
    writer.WriteBuffer(0u, out.Handle(), 1024u, 1024u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);   // binding 0: bytes 1024 to 2047
    DescriptorWriter nothing;                                                               // no writes at all
    Result<void> refused;
    Result<void> pushed;
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.pipeline);
        refused = PushDescriptors(device, cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, nothing);
                                                  // refused: InvalidArgument, and nothing recorded
        pushed = PushDescriptors(device, cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, writer);
                                                  // pushed: success; recorded: set 0's binding 0 is out's bytes 1024 to 2047
        vkCmdDispatch(cb, 4u, 1u, 1u);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    // ran: success. out's words 256 to 511 filled; the validation layer reported nothing
    CHECK(!refused && refused.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(pushed.HasValue() && ran.HasValue() && Filled(out, 256u) && Zero(out, 0u));
    CHECK(ValidationErrorsOnThisThread() == before);
    WRONG("refused_as_feature", !refused && refused.GetError().Code() == ErrorCode::FeatureUnsupported);
}
TRACE(byhand_step14)
{
    Gpu& gpu = PushGpu();
    // the detail of the empty push's refusal
    DescriptorWriter nothing;
    auto r = PushDescriptors(gpu.device, VK_NULL_HANDLE, VK_PIPELINE_BIND_POINT_COMPUTE, VK_NULL_HANDLE, 0u, nothing);
    CHECK(!r && r.GetError().Code() == ErrorCode::InvalidArgument &&
          r.GetError().Detail() == "the writer holds no writes, and a push needs at least one (VUID-vkCmdPushDescriptorSet-descriptorWriteCount-arraylength)");
    // a device made without the extension: vkGetDeviceProcAddr gives null, and the push is refused first
    auto without = MakeGpu(false);
    CHECK(vkGetDeviceProcAddr(without->device.Handle(), "vkCmdPushDescriptorSetKHR") == nullptr);
    CHECK(vkGetDeviceProcAddr(gpu.device.Handle(), "vkCmdPushDescriptorSetKHR") != nullptr);
    auto f = PushDescriptors(without->device, VK_NULL_HANDLE, VK_PIPELINE_BIND_POINT_COMPUTE, VK_NULL_HANDLE, 0u, nothing);
    CHECK(!f && f.GetError().Code() == ErrorCode::FeatureUnsupported &&
          f.GetError().Detail() == "vkCmdPushDescriptorSetKHR is not available: the device was made without VK_KHR_push_descriptor "
                                   "(DeviceBuilder::AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME))");
    WRONG("writes_first", !f && f.GetError().Code() == ErrorCode::InvalidArgument);
    WRONG("refused_as_feature", !r && r.GetError().Code() == ErrorCode::FeatureUnsupported);
}

// =====================================================================================================================
// Step 15
TRACE(step15)
{
    DescriptorSetLayoutBuilder a;
    a.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT, 4u)          // a's binding 0: 4 storage buffers
     .AddBinding(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);             // a's binding 1: a uniform buffer
    DescriptorSetLayoutBuilder b;
    b.AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT, 2u)          // b's binding 0: 2 storage buffers
     .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT);     // b's binding 1: a dynamic one
    const std::vector<DescriptorBinding>& from = a.Desc().bindings;
    const std::vector<DescriptorBinding>& to = b.Desc().bindings;
    std::vector<std::string> fine = ValidateDescriptorCopy(from, to, DescriptorCopy{0u, 2u, 0u, 0u, 2u}, false);
                                                // fine: empty. a's elements 2 and 3 into b's 0 and 1
    CHECK(fine.empty());
    std::vector<std::string> types = ValidateDescriptorCopy(from, to, DescriptorCopy{1u, 0u, 1u, 0u, 1u}, false);
                                                // types: one message, "source binding 1 and destination binding 1 are
                                                // of different types (VUID-VkCopyDescriptorSet-dstBinding-02632)"
    CHECK(types.size() == 1u && types[0] == std::string("source binding 1 and destination binding 1 are of different types (VUID-VkCopyDescriptorSet-") + "dstBinding-02632)");
    WRONG("types_not_compared", types.empty());
}
TRACE(byhand_step15)
{
    const std::string V = "(VUID-VkCopyDescriptorSet-";
    const auto a = Bindings({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4u), B(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
    const auto b = Bindings({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u), B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)});
    const auto empty = Bindings({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0u)});
    auto one = [](const std::vector<std::string>& m, const std::string& text) { return m.size() == 1u && m[0] == text; };
    CHECK(one(ValidateDescriptorCopy(a, b, DescriptorCopy{3u, 0u, 0u, 0u, 1u}, false), "the source set layout has no binding 3 " + V + "srcBinding-00345)"));
    CHECK(one(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 0u, 7u, 0u, 1u}, false), "the destination set layout has no binding 7 " + V + "dstBinding-00347)"));
    CHECK(one(ValidateDescriptorCopy(empty, b, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false), "source binding 0 has no descriptors " + V + "srcBinding-12533)"));
    CHECK(one(ValidateDescriptorCopy(a, empty, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false), "destination binding 0 has no descriptors " + V + "dstBinding-12534)"));
    CHECK(one(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 0u, 0u, 0u, 0u}, false), "a copy of no descriptors"));
    CHECK(one(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 3u, 0u, 0u, 2u}, false),
              "the copy reads elements 3 to 4 of source binding 0, which has 4 " + V + "srcArrayElement-00346)"));
    CHECK(one(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 0u, 0u, 1u, 2u}, false),
              "the copy writes elements 1 to 2 of destination binding 0, which has 2 " + V + "dstArrayElement-00348)"));
    CHECK(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 2u, 0u, 0u, 2u}, false).empty());   // elements 2 and 3 of 4 into 0 and 1 of 2
    // both missing, and a count of 0: all three reported, then nothing more
    const auto all = ValidateDescriptorCopy(a, b, DescriptorCopy{3u, 0u, 7u, 0u, 0u}, false);
    CHECK(all.size() == 3u && Has(all, "00345") && Has(all, "00347") && Has(all, "a copy of no descriptors"));
    const auto both = ValidateDescriptorCopy(a, b, DescriptorCopy{3u, 0u, 7u, 0u, 1u}, false);
    CHECK(both.size() == 2u && Has(both, "00345") && Has(both, "00347"));
    WRONG("stop_at_source", both.size() == 1u && Has(both, "00345"));
    // samplers
    auto samplers = Bindings({B(0u, VK_DESCRIPTOR_TYPE_SAMPLER), B(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)});
    auto fixed = samplers;
    fixed[0].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5A})};
    fixed[1].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5B})};
    CHECK(one(ValidateDescriptorCopy(samplers, fixed, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false),
              "destination binding 0 has immutable samplers, which a copy may not replace " + V + "dstBinding-02753)"));
    CHECK(ValidateDescriptorCopy(fixed, samplers, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false).empty());
    const auto combined = ValidateDescriptorCopy(samplers, fixed, DescriptorCopy{1u, 0u, 1u, 0u, 1u}, false);
    CHECK(combined.empty());
    WRONG("immutable_any_type", combined.size() == 1u && Has(combined, "02753"));
    // overlap
    const auto over = ValidateDescriptorCopy(a, a, DescriptorCopy{0u, 0u, 0u, 1u, 2u}, true);
    CHECK(one(over, "within one set, the copy's source and destination elements overlap " + V + "srcSet-00349)"));
    CHECK(ValidateDescriptorCopy(a, a, DescriptorCopy{0u, 0u, 0u, 2u, 2u}, true).empty());
    const auto twoSets = ValidateDescriptorCopy(a, a, DescriptorCopy{0u, 0u, 0u, 1u, 2u}, false);
    CHECK(twoSets.empty());
    WRONG("overlap_two_sets", twoSets.size() == 1u && Has(twoSets, "00349"));
    const auto pair = Bindings({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u), B(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u)});
    const auto twoBindings = ValidateDescriptorCopy(pair, pair, DescriptorCopy{0u, 0u, 1u, 0u, 1u}, true);
    CHECK(twoBindings.empty());
    WRONG("overlap_any_binding", twoBindings.size() == 1u && Has(twoBindings, "00349"));
}

// =====================================================================================================================
// Step 16: sets a and b of one set layout (one storage buffer); a written with out, bytes 4096 to 5119, b with bytes 0 to 1023
TRACE(step16)
{
    Gpu& gpu = PushGpu();                                                                                          //~
    Device& device = gpu.device;                                                                                   //~
    CommandPool& pool = *gpu.pool;                                                                                 //~
    Buffer out = ZeroBuffer(gpu, 8192u);                                                                           //~
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);  //~
    auto sets = DescriptorAllocatorBuilder().Build(device);                                                        //~
    if (!layout || !sets) { CHECK(false); return; }                                                                //~
    auto sa = sets->Allocate(*layout);                                                                             //~
    auto sb = sets->Allocate(*layout);                                                                             //~
    if (!sa || !sb) { CHECK(false); return; }                                                                      //~
    VkDescriptorSet a = *sa;                                                                                       //~
    VkDescriptorSet b = *sb;                                                                                       //~
    DescriptorWriter().WriteBuffer(0u, out.Handle(), 4096u, 1024u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(device, a);  //~
    // b first written with bytes 0 to 1023: the copy must replace it (a copy never made fills words 0 to 255)     //~
    DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, 1024u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(device, b);  //~
    const Fill fill(device.Handle(), {layout->Handle()});                                                          //~
    const uint64_t before = ValidationErrorsOnThisThread();                                                        //~
    VkCopyDescriptorSet made = MakeDescriptorCopy(a, b, DescriptorCopy{1u, 2u, 3u, 4u, 5u});
                     // made: sType VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET, pNext null; srcSet a, srcBinding 1,
                     // srcArrayElement 2; dstSet b, dstBinding 3, dstArrayElement 4; descriptorCount 5
    CHECK(made.sType == VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET && made.pNext == nullptr && made.srcSet == a && made.srcBinding == 1u &&
          made.srcArrayElement == 2u && made.dstSet == b && made.dstBinding == 3u && made.dstArrayElement == 4u && made.descriptorCount == 5u);
    WRONG("elements_swapped", made.srcArrayElement == 4u && made.dstArrayElement == 2u);
    WRONG("dst_binding_from_src", made.dstBinding == 1u);
    const DescriptorCopy first{0u, 0u, 0u, 0u, 1u};                        // binding 0, element 0 into binding 0, element 0
    CopyDescriptors(device, a, b, std::span<const DescriptorCopy>(&first, 1u));   // b's binding 0: out, bytes 4096 to 5119
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.pipeline);
        BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, fill.layout, 0u, b);   // recorded: b at set 0, no offsets
        vkCmdDispatch(cb, 4u, 1u, 1u);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
    });
    // ran: success. out's words 1024 to 1279 filled: the range a was written with; no validation message
    CHECK(ran.HasValue() && Filled(out, 1024u) && Zero(out, 0u));
    CHECK(ValidationErrorsOnThisThread() == before);
}
