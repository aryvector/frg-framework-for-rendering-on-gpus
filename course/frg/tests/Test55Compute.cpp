/**
 * @file    Test55Compute.cpp
 * @brief   Lesson 55. Compute pipelines: the dispatch arithmetic, the device's limits and the checks against them, and
 *          the compute pipeline builder, judged by what its pipelines write.
 */
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test55Spirv.hpp"
#include "TestSupport.hpp"
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Core/Log.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Commands/Recording.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <optional>
#include <string>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;

namespace
{
ComputeLimits Typical()
{
    ComputeLimits limits;
    limits.maxWorkGroupCount[0] = 65535u;
    limits.maxWorkGroupCount[1] = 65535u;
    limits.maxWorkGroupCount[2] = 65535u;
    limits.maxWorkGroupSize[0] = 1024u;
    limits.maxWorkGroupSize[1] = 1024u;
    limits.maxWorkGroupSize[2] = 64u;
    limits.maxWorkGroupInvocations = 1024u;
    limits.maxSharedMemorySize = 32768u;
    return limits;
}

bool Has(const std::vector<std::string>& messages, const std::string& part)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(part) != std::string::npos; });
}

std::string All(const std::vector<std::string>& messages)
{
    std::string s;
    for (const std::string& m : messages) s += "\n  " + m;
    return s.empty() ? std::string(" none") : s;
}

struct Quiet final
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Quiet() { Log::Reset(); Log::AddSink(sink); }
    ~Quiet() { Log::Reset(); }
};

VkPipelineLayout FakeLayout() { return reinterpret_cast<VkPipelineLayout>(uintptr_t(0x1234)); }
VkDescriptorSetLayout FakeSetLayout() { return reinterpret_cast<VkDescriptorSetLayout>(uintptr_t(0x5678)); }
VkPipelineCache FakeCache() { return reinterpret_cast<VkPipelineCache>(uintptr_t(0x9abc)); }
VkShaderModule FakeModule() { return reinterpret_cast<VkShaderModule>(uintptr_t(0xdef0)); }

// One storage buffer of 256 words at set 0, binding 0, and a dispatch of 4 groups of 64 over it.
struct ComputeRig
{
    std::unique_ptr<FRG::Test::Kit> kit;
    std::optional<DescriptorSetLayout> layout;
    std::optional<DescriptorAllocator> sets;
    std::optional<Buffer> out;
    VkDescriptorSet set{VK_NULL_HANDLE};
    explicit ComputeRig(const std::function<void(DeviceBuilder&)>& tweak = {}) : kit(FRG::Test::MakeKit(tweak))
    {
        auto l = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto a = DescriptorAllocator::Create(kit->gpu.device);
        REQUIRE((l && a));
        layout.emplace(std::move(l).Value());
        sets.emplace(std::move(a).Value());
        auto s = sets->Allocate(*layout);
        REQUIRE(s);
        set = *s;
        out.emplace(FRG::Test::MakeBuffer(*kit, 256u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached));
        std::memset(out->MappedData(), 0, 256u * 4u);
        DescriptorWriter().WriteBuffer(0u, out->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, set);
    }
    ~ComputeRig()
    {
        out.reset();
        sets.reset();
        layout.reset();
    }
    void Record(VkCommandBuffer cb, const Pipeline& p, uint32_t groups) const
    {
        p.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, p.Layout(), 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, groups, 1u, 1u);
    }
    void Dispatch(const Pipeline& p, const std::function<void(VkCommandBuffer)>& before = {})
    {
        std::memset(out->MappedData(), 0, 256u * 4u);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            if (before) before(cb);
            Record(cb, p, 4u);
        });
    }
    // Whether the buffer holds fill.comp's values, i * 7 + 1, in all 256 words.
    bool Filled() const
    {
        const auto v = FRG::Test::Words(*out, 256u);
        for (uint32_t i = 0; i < 256u; ++i)
            if (v[i] != i * 7u + 1u) return false;
        return true;
    }
};
} // namespace

TEST_SUITE("L55")
{

// ------------------------------------------------------------------ Step 9: rounding a problem into workgroups

FRG_TEST("An exact multiple needs exactly that many groups",
         "The easy case, and the one that hides the bug in the next test.",
         "256 / 8 is 32, with nothing left over.")
{
    const auto groups = DispatchFor(DispatchSize{256u, 256u, 1u}, DispatchSize{8u, 8u, 1u});
    CHECK(groups.x == 32u);
    CHECK(groups.y == 32u);
    CHECK(groups.z == 1u);
}

FRG_TEST("A remainder rounds up, never down",
         "250 pixels at 8 per group needs 32 groups, not 31. Rounding down drops the last two columns, and the image looks "
         "almost right, which is worse than failing.",
         "Divide, then add one when something was left over, on every axis.")
{
    const auto groups = DispatchFor(DispatchSize{250u, 250u, 1u}, DispatchSize{8u, 8u, 1u});
    CHECK(groups.x == 32u);
    CHECK(groups.y == 32u);
    CHECK(DispatchFor(DispatchSize{1000u, 1u, 1u}, DispatchSize{64u, 1u, 1u}).x == 16u);
}

FRG_TEST("One item still needs one group",
         "The smallest case. A count of zero dispatches nothing at all, silently.",
         "1 / 8 is 0, with 1 left over: one group.")
{
    const auto groups = DispatchFor(DispatchSize{1u, 1u, 1u}, DispatchSize{8u, 8u, 1u});
    CHECK(groups.x == 1u);
    CHECK(groups.y == 1u);
}

FRG_TEST("Rounding up does not overflow near the top of the range",
         "The textbook (problem + local - 1) / local adds before it divides, and for a problem within local of 2^32 the sum "
         "wraps: 4,294,967,295 items at 64 per group becomes 0 groups, and the dispatch silently does nothing.",
         "Divide, then add one if there was a remainder: problem / local + (problem % local != 0).")
{
    CHECK(DispatchFor({0xFFFFFFFFu, 1u, 1u}, {64u, 1u, 1u}).x == 67108864u);
    CHECK(DispatchFor({0xFFFFFFFFu, 1u, 1u}, {1u, 1u, 1u}).x == 0xFFFFFFFFu);
    CHECK(DispatchFor({0xFFFFFFC1u, 1u, 1u}, {64u, 1u, 1u}).x == 67108864u);   // 2^32 - 63: the first to wrap
    CHECK(DispatchFor({1u, 0xFFFFFFFFu, 1u}, {1u, 64u, 1u}).y == 67108864u);
    CHECK(DispatchFor({1u, 1u, 0xFFFFFFFFu}, {1u, 1u, 64u}).z == 67108864u);
}

FRG_TEST("A local size of zero does not divide by zero",
         "A size worked out wrong, or copied from something that held 0, reaches here more often than you would like. "
         "A crash in dispatch arithmetic is a poor way "
         "to find out.",
         "Decide what it means and be consistent. These tests expect zero groups: no work per group means no groups.")
{
    const auto groups = DispatchFor(DispatchSize{256u, 256u, 1u}, DispatchSize{0u, 8u, 1u});
    CHECK(groups.x == 0u);
    CHECK(groups.y == 32u);
    CHECK(DispatchFor(DispatchSize{256u, 256u, 5u}, DispatchSize{8u, 8u, 0u}).z == 0u);
}

// ------------------------------------------------------------------ Step 10: the device's limits

FRG_TEST("QueryComputeLimits reads the device's limits, at least the specification's minimums",
         "Every check of a dispatch needs the device's numbers; a limit read from the wrong field, or left at 0, refuses "
         "every dispatch or none.",
         "vkGetPhysicalDeviceProperties: each of the four maxCompute fields, all three axes. The minimums are the "
         "specification's: 65535 groups, 128 x 128 x 64 and 128 invocations a group, 16384 bytes.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(gpu.device.PhysicalHandle(), &props);
    const VkPhysicalDeviceLimits& want = props.limits;
    const ComputeLimits got = QueryComputeLimits(gpu.device.PhysicalHandle());
    for (int i = 0; i < 3; ++i)
    {
        CHECK_MESSAGE(got.maxWorkGroupCount[i] == want.maxComputeWorkGroupCount[i], "maxWorkGroupCount[" << i << "]");
        CHECK_MESSAGE(got.maxWorkGroupSize[i] == want.maxComputeWorkGroupSize[i], "maxWorkGroupSize[" << i << "]");
        CHECK(got.maxWorkGroupCount[i] >= 65535u);
    }
    CHECK(got.maxWorkGroupInvocations == want.maxComputeWorkGroupInvocations);
    CHECK(got.maxSharedMemorySize == want.maxComputeSharedMemorySize);
    CHECK(got.maxWorkGroupSize[0] >= 128u);
    CHECK(got.maxWorkGroupSize[1] >= 128u);
    CHECK(got.maxWorkGroupSize[2] >= 64u);
    CHECK(got.maxWorkGroupInvocations >= 128u);
    CHECK(got.maxSharedMemorySize >= 16384u);
}

// ------------------------------------------------------------------ Step 11: checking a dispatch against the device

FRG_TEST("A dispatch within every limit produces no messages",
         "The ordinary path. Validation that fires on correct input is worse than none, because it teaches people to ignore "
         "it.",
         "Return an empty vector. Exactly at a limit is within it.")
{
    CHECK(ValidateDispatch(DispatchSize{32u, 32u, 1u}, DispatchSize{8u, 8u, 1u}, Typical()).empty());
    CHECK(ValidateDispatch(DispatchSize{65535u, 65535u, 65535u}, DispatchSize{1024u, 1u, 1u}, Typical()).empty());
    CHECK(ValidateDispatch(DispatchSize{1u, 1u, 1u}, DispatchSize{16u, 1u, 64u}, Typical()).empty());
}

FRG_TEST("Too many groups on one axis is reported, with the numbers and the rule",
         "Exceeding maxComputeWorkGroupCount is undefined behaviour, not an error: without the validation layer nothing "
         "says so. A message that names the axis, the count and the limit says what to change.",
         "\"group count x 70000 is more than maxComputeWorkGroupCount[0], 65535 (VUID-vkCmdDispatch-groupCountX-00386)\".")
{
    const auto messages = ValidateDispatch(DispatchSize{70000u, 1u, 1u}, DispatchSize{8u, 8u, 1u}, Typical());
    REQUIRE_MESSAGE(messages.size() == 1u, "the messages:" << All(messages));
    CHECK(messages[0] == "group count x 70000 is more than maxComputeWorkGroupCount[0], 65535 (VUID-vkCmdDispatch-groupCountX-00386)");
}

FRG_TEST("Each axis is checked against its own limit",
         "The three axes have their own limits, and a device's z is often smaller: Vulkan's minimum sizes are 128, 128 "
         "and 64. One number for all three passes a dispatch past the device's limit.",
         "maxWorkGroupCount[i] and maxWorkGroupSize[i] for axis i, with that axis's VUID: 00386, 00387, 00388 for the "
         "counts; 06429, 06430, 06431 for the sizes.")
{
    const ComputeLimits limits = Typical();
    const auto y = ValidateDispatch(DispatchSize{1u, 65536u, 1u}, DispatchSize{1u, 1u, 1u}, limits);
    CHECK_MESSAGE((y.size() == 1u && Has(y, "group count y 65536") && Has(y, "maxComputeWorkGroupCount[1], 65535") && Has(y, "groupCountY-00387")),
                  "the messages:" << All(y));
    const auto z = ValidateDispatch(DispatchSize{1u, 1u, 70000u}, DispatchSize{1u, 1u, 1u}, limits);
    CHECK_MESSAGE((z.size() == 1u && Has(z, "group count z 70000") && Has(z, "groupCountZ-00388")), "the messages:" << All(z));
    const auto size = ValidateDispatch(DispatchSize{1u, 1u, 1u}, DispatchSize{1u, 1u, 65u}, limits);
    CHECK_MESSAGE((size.size() == 1u && Has(size, "local size z 65 is more than maxComputeWorkGroupSize[2], 64") && Has(size, "z-06431")),
                  "the messages:" << All(size));
    const auto x = ValidateDispatch(DispatchSize{1u, 1u, 1u}, DispatchSize{1025u, 1u, 1u}, limits);
    CHECK_MESSAGE((Has(x, "local size x 1025 is more than maxComputeWorkGroupSize[0], 1024 (VUID-RuntimeSpirv-x-06429)")), "the messages:" << All(x));
    const auto sy = ValidateDispatch(DispatchSize{1u, 1u, 1u}, DispatchSize{1u, 1025u, 1u}, limits);
    CHECK_MESSAGE((Has(sy, "local size y 1025 is more than maxComputeWorkGroupSize[1], 1024 (VUID-RuntimeSpirv-y-06430)")), "the messages:" << All(sy));
    ComputeLimits uneven = limits;                              // counts that differ by axis, as a device's may
    uneven.maxWorkGroupCount[1] = 100u;
    uneven.maxWorkGroupCount[2] = 10u;
    CHECK_MESSAGE(ValidateDispatch(DispatchSize{200u, 1u, 1u}, DispatchSize{1u, 1u, 1u}, uneven).empty(), "x was held to another axis's count");
    const auto y100 = ValidateDispatch(DispatchSize{1u, 200u, 1u}, DispatchSize{1u, 1u, 1u}, uneven);
    CHECK_MESSAGE((y100.size() == 1u && Has(y100, "group count y 200 is more than maxComputeWorkGroupCount[1], 100")), "the messages:" << All(y100));
    const auto z10 = ValidateDispatch(DispatchSize{1u, 1u, 11u}, DispatchSize{1u, 1u, 1u}, uneven);
    CHECK_MESSAGE((z10.size() == 1u && Has(z10, "group count z 11 is more than maxComputeWorkGroupCount[2], 10")), "the messages:" << All(z10));
}

FRG_TEST("The invocation product is a separate limit",
         "This is the one people miss. 32 x 32 x 1 is inside every per-axis limit and is 1024 invocations; a device with a "
         "lower maxComputeWorkGroupInvocations does not allow it, and the per-axis checks all passed.",
         "Multiply the three local sizes, in 64 bits, and compare against maxWorkGroupInvocations, as well as the per-axis "
         "checks: \"local size 32 x 32 x 1 is 1024 invocations, more than maxComputeWorkGroupInvocations, 256 "
         "(VUID-RuntimeSpirv-x-06432)\".")
{
    auto limits = Typical();
    limits.maxWorkGroupInvocations = 256u;
    const auto messages = ValidateDispatch(DispatchSize{1u, 1u, 1u}, DispatchSize{32u, 32u, 1u}, limits);
    REQUIRE_MESSAGE(messages.size() == 1u, "the messages:" << All(messages));
    CHECK(messages[0] == "local size 32 x 32 x 1 is 1024 invocations, more than maxComputeWorkGroupInvocations, 256 (VUID-RuntimeSpirv-x-06432)");
    limits.maxWorkGroupInvocations = 1024u;
    CHECK(ValidateDispatch(DispatchSize{1u, 1u, 1u}, DispatchSize{32u, 32u, 1u}, limits).empty());
    limits.maxWorkGroupSize[0] = limits.maxWorkGroupSize[1] = limits.maxWorkGroupSize[2] = 0xFFFFFFFFu;
    const auto huge = ValidateDispatch(DispatchSize{1u, 1u, 1u}, DispatchSize{65536u, 65536u, 1u}, limits);
    CHECK_MESSAGE(Has(huge, "is 4294967296 invocations"), "65536 x 65536 wrapped to 0 in 32 bits; the messages:" << All(huge));
}

FRG_TEST("Several violations are all reported",
         "Same argument as device selection and pipeline validation: one message per run means one fix per run.",
         "Collect, do not return early: the counts of every axis, then the sizes, then the product.")
{
    auto limits = Typical();
    limits.maxWorkGroupInvocations = 64u;
    const auto messages = ValidateDispatch(DispatchSize{70000u, 70000u, 1u}, DispatchSize{32u, 32u, 1u}, limits);
    REQUIRE_MESSAGE(messages.size() == 3u, "the messages:" << All(messages));
    CHECK(messages[0].find("group count x") == 0u);
    CHECK(messages[1].find("group count y") == 0u);
    CHECK(messages[2].find("local size 32 x 32 x 1") == 0u);
}

FRG_TEST("Shared memory is checked against its own limit",
         "The validation layer reports a pipeline that asks for more shared memory than the device has; the driver need not, "
         "and the course's GPU did not. The number also decides how large a tile a workgroup can hold.",
         "A comparison: at the limit fits, a byte more does not. Core Vulkan guarantees 16 KB (the Roadmap 2026 profile, "
         "32 KB).")
{
    const auto limits = Typical();
    CHECK(SharedMemoryFits(16384u, limits));
    CHECK(SharedMemoryFits(32768u, limits));
    CHECK_FALSE(SharedMemoryFits(32769u, limits));
    CHECK_FALSE(SharedMemoryFits(49152u, limits));
}

FRG_TEST("ValidateDispatch refuses what the validation layer objects to",
         "The check is only worth having if it is Vulkan's: a group count it allows must draw no validation error when the "
         "dispatch is recorded, and one it refuses must draw one.",
         "The device's own limits from QueryComputeLimits; a dispatch of the limit and one of the limit plus one on each "
         "axis, each recorded into a command buffer that is never submitted, counting the layer's errors.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: there is nothing to agree with");
    ComputeRig rig;
    auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(FRG::Test::k_fill_comp)).AddDescriptorSetLayout(*rig.layout).Build(rig.kit->gpu.device);
    REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
    const ComputeLimits limits = QueryComputeLimits(rig.kit->gpu.device.PhysicalHandle());
    const DispatchSize local{64u, 1u, 1u};
    uint32_t disagree = 0u;
    std::string first;
    Quiet q;   // the layer's errors go to memory; its destructor restores the log on any exit, a failed REQUIRE included
    for (int axis = 0; axis < 3; ++axis)
        for (uint32_t extra : {0u, 1u})
        {
            DispatchSize groups{1u, 1u, 1u};
            uint32_t* g = axis == 0 ? &groups.x : axis == 1 ? &groups.y : &groups.z;
            *g = limits.maxWorkGroupCount[axis] + extra;
            const bool allowed = ValidateDispatch(groups, local, limits).empty();
            auto cb = rig.kit->pool->AllocatePrimary();
            REQUIRE(cb);
            VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            const FRG::Test::ValidationWatch recorded;
            vkBeginCommandBuffer(*cb, &begin);
            pipeline->Bind(*cb);
            vkCmdBindDescriptorSets(*cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &rig.set, 0u, nullptr);
            vkCmdDispatch(*cb, groups.x, groups.y, groups.z);   // recorded only: a dispatch past a limit is never run
            vkEndCommandBuffer(*cb);
            const bool objected = recorded.New() != 0u;
            if (allowed == objected && disagree++ == 0u)
                first = std::string("axis ") + "xyz"[axis] + ", " + std::to_string(*g) + " groups: ValidateDispatch " +
                        (allowed ? "allowed it" : "refused it") + ", the validation layer " + (objected ? "objected" : "did not");
        }
    CHECK_MESSAGE(disagree == 0u, disagree << " dispatches where the two disagree; the first: " << first);
}

// ------------------------------------------------------------------ Step 12: the builder's setters

FRG_TEST("The remaining compute setters land in the description, and Reset clears them",
         "Full subgroups for cooperative matrices (Lesson 153), a layout shared between pipelines, reflection instead of "
         "hand-typed ranges, a set layout or a cache given as a handle: each is one setter.",
         "A default where the value was set means the setter did not store it; the shader declares 4 bytes of push "
         "constants, and a shader with no push block must add no range. Stage flags missing from the create-info mean they "
         "never reached the description's shader. Values that survive Reset mean it did not return the description to its "
         "defaults.")
{
    auto reflected = ReflectSpirv(std::span<const uint32_t>(FRG::Test::k_special_comp));
    REQUIRE(reflected);
    ComputePipelineBuilder b;
    b.AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_ALLOW_VARYING_SUBGROUP_SIZE_BIT)
        .AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT).AddLayoutFromReflection(*reflected).SetLayout(FakeLayout())
        .SetDebugName("blur").AddDescriptorSetLayout(FakeSetLayout()).SetCache(FakeCache());
    const VkPipelineShaderStageCreateFlags both =
        VK_PIPELINE_SHADER_STAGE_CREATE_ALLOW_VARYING_SUBGROUP_SIZE_BIT | VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT;
    CHECK_MESSAGE(b.Desc().shader.flags == both, "AddStageFlags twice keeps both");
    REQUIRE(b.Desc().pushConstants.size() == 1u);
    CHECK((b.Desc().pushConstants[0].stageFlags == VK_SHADER_STAGE_COMPUTE_BIT && b.Desc().pushConstants[0].size == 4u));
    auto plain = ReflectSpirv(std::span<const uint32_t>(FRG::Test::k_fill_comp));   // no push block
    REQUIRE(plain);
    REQUIRE(plain->pushConstantSize == 0u);
    CHECK_MESSAGE(ComputePipelineBuilder().AddLayoutFromReflection(*plain).Desc().pushConstants.empty(),
                  "a shader with no push block gave a push-constant range: a range of size 0 makes the pipeline layout invalid");
    CHECK(b.Desc().layout == FakeLayout());
    CHECK(b.Desc().debugName == "blur");
    REQUIRE(b.Desc().setLayouts.size() == 1u);
    CHECK(b.Desc().setLayouts[0] == FakeSetLayout());
    CHECK(b.Desc().cache == FakeCache());
    const auto info = MakeComputePipelineCreateInfo(b.Desc(), FakeModule(), FakeLayout());
    CHECK(info.stage.flags == both);
    Specialization three;
    three.entries = {{0u, 0u, 4u}};
    three.data = {3u};
    b.SetSpecialization(three);
    CHECK(b.Desc().shader.specialization == &three);
    b.Reset();
    CHECK((b.Desc().pushConstants.empty() && b.Desc().setLayouts.empty() && b.Desc().layout == VK_NULL_HANDLE && b.Desc().cache == VK_NULL_HANDLE &&
           b.Desc().debugName.empty() && b.Desc().shader.flags == 0u && b.Desc().shader.specialization == nullptr));
    CHECK(b.Desc().shader.stage == ShaderStage::Compute);
}

FRG_TEST("Each SetShader replaces the shader, and keeps what it was given",
         "A compute pipeline has one shader: a second SetShader must not leave the first one's words or module behind, or "
         "Build would use the wrong one.",
         "Each form starts the shader afresh, stage compute: words kept as words, a ShaderCode's SPIR-V kept as words, a "
         "module kept as the handle. Afresh means the entry point, specialization and stage flags too: SetShader comes "
         "first.")
{
    ComputePipelineBuilder b;
    b.SetShader(std::span<const uint32_t>(FRG::Test::k_fill_comp));
    CHECK(b.Desc().shader.spirv.size() == std::size(FRG::Test::k_fill_comp));
    CHECK(b.Desc().shader.stage == ShaderStage::Compute);
    b.SetShader(FakeModule());
    CHECK(b.Desc().shader.module == FakeModule());
    CHECK(b.Desc().shader.spirv.empty());
    ShaderCode code;
    code.stage = ShaderStage::Compute;
    code.spirv.assign(std::begin(FRG::Test::k_special_comp), std::end(FRG::Test::k_special_comp));
    b.SetShader(code);
    CHECK(b.Desc().shader.spirv == code.spirv);
    CHECK(b.Desc().shader.module == VK_NULL_HANDLE);
    b.SetShader(std::filesystem::path("cull.comp"));
    CHECK(b.Desc().shader.spirv.empty());
    CHECK(b.Desc().shader.file == std::filesystem::path("cull.comp"));
    b.SetShader(FakeModule());
    b.SetShader(std::span<const uint32_t>(FRG::Test::k_fill_comp));
    CHECK_MESSAGE(b.Desc().shader.module == VK_NULL_HANDLE, "words given after a module left the module behind");
    b.SetShader(std::filesystem::path("cull.comp"));
    b.SetShader(FakeModule());
    CHECK_MESSAGE(b.Desc().shader.file.empty(), "a module given after a file left the file behind");
    Specialization one;
    one.entries = {{0u, 0u, 4u}};
    one.data = {1u};
    b.SetEntryPoint("other").SetSpecialization(one).AddStageFlags(VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT);
    b.SetShader(std::span<const uint32_t>(FRG::Test::k_fill_comp));
    CHECK_MESSAGE((b.Desc().shader.entryPoint == "main" && b.Desc().shader.specialization == nullptr && b.Desc().shader.flags == 0u),
                  "the entry point, specialization or stage flags set before SetShader survived it: SetShader starts the "
                  "shader afresh, as the header says, so they are set after it");
}

FRG_TEST("A compute builder takes a real pipeline cache",
         "Compute pipelines are cached exactly as graphics ones are (Lesson 47).",
         "A missing handle means SetCache did not take the cache's Handle().")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    auto cache = PipelineCache::Create(gpu.device);
    REQUIRE(cache);
    ComputePipelineBuilder b;
    b.SetCache(*cache);
    CHECK(b.Desc().cache == cache->Handle());
}

// ------------------------------------------------------------------ Step 13: Build, judged by what the pipelines write

FRG_TEST("A compute pipeline built by the engine dispatches, and writes what its shader says",
         "Every compute app from Lesson 56 on (blurs, particle updates, the path tracer) is a pipeline like this one.",
         "A validation error at the dispatch naming the bind point means the pipeline says it is graphics: Build must set it "
         "to compute, and Bind use it. Nothing written means the stage never reached vkCreateComputePipelines, or the layout "
         "lacks the set the shader writes through. An error about a destroyed layout means a layout given with SetLayout was "
         "destroyed with the first pipeline: it is yours.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        ComputeRig rig;
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(FRG::Test::k_fill_comp)).AddDescriptorSetLayout(*rig.layout).Build(rig.kit->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        CHECK_MESSAGE(pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_COMPUTE, "a compute pipeline reports bind point " << int(pipeline->BindPoint()));
        rig.Dispatch(*pipeline);
        CHECK_MESSAGE(rig.Filled(), "the shader's values are not in the buffer");
        // A layout of yours: used, and left alive when the pipeline goes. Build twice with it, then destroy it here.
        VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        const VkDescriptorSetLayout setLayout = rig.layout->Handle();
        li.setLayoutCount = 1u;
        li.pSetLayouts = &setLayout;
        VkPipelineLayout mine = VK_NULL_HANDLE;
        REQUIRE(vkCreatePipelineLayout(rig.kit->gpu.device.Handle(), &li, nullptr, &mine) == VK_SUCCESS);
        for (int round = 0; round < 2; ++round)
        {
            auto withMine = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(FRG::Test::k_fill_comp)).SetLayout(mine).Build(rig.kit->gpu.device);
            REQUIRE_MESSAGE(withMine, "Build with your layout failed: " << (withMine ? "" : withMine.GetError().Detail()));
            CHECK(withMine->Layout() == mine);
            rig.Dispatch(*withMine);
            CHECK_MESSAGE(rig.Filled(), "round " << round << ": the shader's values are not in the buffer");
        }
        vkDestroyPipelineLayout(rig.kit->gpu.device.Handle(), mine, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A compute pipeline builds from each way of giving its shader",
         "Words compiled ahead, code compiled while the program runs, a module shared between pipelines, a file: an app uses "
         "whichever it has, and each must reach the same pipeline.",
         "A module given (ShaderModule or VkShaderModule) is used as it is and never destroyed: the test uses it again after "
         "Build. Words and ShaderCode become a module made here; a file is loaded with LoadShaderCode, a .spv as it is.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        ComputeRig rig;
        const Device& device = rig.kit->gpu.device;
        auto module = ShaderModule::Create(device, std::span<const uint32_t>(FRG::Test::k_fill_comp), ShaderStage::Compute);
        REQUIRE_MESSAGE(module, "ShaderModule::Create failed: " << (module ? "" : module.GetError().Detail()));
        ShaderCode code;
        code.stage = ShaderStage::Compute;
        code.spirv.assign(std::begin(FRG::Test::k_fill_comp), std::end(FRG::Test::k_fill_comp));
        const std::filesystem::path file = std::filesystem::temp_directory_path() / "frg_test55_fill.comp.spv";
        std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(FRG::Test::k_fill_comp), sizeof FRG::Test::k_fill_comp);
        const struct { const char* what; std::function<void(ComputePipelineBuilder&)> set; } forms[] = {
            {"a ShaderCode", [&](ComputePipelineBuilder& b) { b.SetShader(code); }},
            {"a ShaderModule", [&](ComputePipelineBuilder& b) { b.SetShader(*module); }},
            {"a VkShaderModule", [&](ComputePipelineBuilder& b) { b.SetShader(module->Handle()); }},
            {"a .spv file", [&](ComputePipelineBuilder& b) { b.SetShader(file); }},
        };
        for (const auto& form : forms)
        {
            ComputePipelineBuilder b;
            form.set(b);
            auto pipeline = b.AddDescriptorSetLayout(*rig.layout).Build(device);
            REQUIRE_MESSAGE(pipeline, form.what << ": Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
            rig.Dispatch(*pipeline);
            CHECK_MESSAGE(rig.Filled(), form.what << ": the shader's values are not in the buffer");
        }
        auto again = ComputePipelineBuilder().SetShader(*module).AddDescriptorSetLayout(*rig.layout).Build(device);
        CHECK_MESSAGE(again, "the module given was destroyed by an earlier Build: " << (again ? "" : again.GetError().Detail()));
        std::filesystem::remove(file);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A specialization constant and a push constant both reach a compute shader",
         "Specialization bakes a value in when the pipeline is built; a push constant changes it with every dispatch. Compute "
         "work uses both: a workgroup size from the device, a frame number each frame.",
         "Values of i + 100 mean the constant never arrived (the shader's default, 1); i times 3 alone means the push range "
         "is missing from the layout, or pushed at another stage. Build points the stage's pSpecializationInfo at the "
         "specialization's Info(); AddPushConstantRange goes into the pipeline layout.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        ComputeRig rig;
        Specialization three;
        three.entries = {{0u, 0u, 4u}};
        three.data = {3u};
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(FRG::Test::k_special_comp)).SetSpecialization(three)
                            .AddDescriptorSetLayout(*rig.layout).AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u).Build(rig.kit->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        rig.Dispatch(*pipeline, [&](VkCommandBuffer cb) {
            const uint32_t add = 100u;
            vkCmdPushConstants(cb, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u, &add);
        });
        const auto v = FRG::Test::Words(*rig.out, 256u);
        CHECK_MESSAGE((v[10] == 130u && v[255] == 865u), "element 10 is " << v[10] << " and 255 is " << v[255] << "; i * 3 + 100 gives 130 and 865");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordPushConstants pushes a typed value, its size from its type",
         "Given in Commands/Recording.hpp: vkCmdPushConstants with sizeof(T) as the size, so the size cannot disagree with "
         "the value. A type that is not trivially copyable, or not a multiple of 4 bytes, does not compile; an offset not a "
         "multiple of 4, or bytes past 128, is asserted, and nothing is pushed.",
         "The shader of the test above, with 200 pushed: i * 3 + 200, 230 and 965. Then 4 bytes at offset 2 and 128 bytes at "
         "offset 4: two assertions.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        ComputeRig rig;
        Specialization three;
        three.entries = {{0u, 0u, 4u}};
        three.data = {3u};
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(FRG::Test::k_special_comp)).SetSpecialization(three)
                            .AddDescriptorSetLayout(*rig.layout).AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u).Build(rig.kit->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        struct Push { uint32_t add; };
        rig.Dispatch(*pipeline, [&](VkCommandBuffer cb) {
            FRG::Commands::RecordPushConstants(cb, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, Push{200u});
        });
        const auto v = FRG::Test::Words(*rig.out, 256u);
        CHECK_MESSAGE((v[10] == 230u && v[255] == 965u), "element 10 is " << v[10] << " and 255 is " << v[255] << "; i * 3 + 200 gives 230 and 965");
        {
            FRG::Test::ExpectAssertions expect;
            FRG::Commands::RecordPushConstants(VK_NULL_HANDLE, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, Push{1u}, 2u);
            FRG::Commands::RecordPushConstants(VK_NULL_HANDLE, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, std::array<uint32_t, 32>{}, 4u);
            CHECK_MESSAGE(expect.Count() == 2u, expect.Count() << " of the 2 pushes past the rules were asserted");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A workgroup size from a specialization constant needs maintenance4, and works with it",
         "local_size_x_id lets the device choose the size: compiled for Vulkan 1.3, as CompileGlsl compiles, it is "
         "LocalSizeId, which the validation layer refuses on a device without maintenance4 (VUID-RuntimeSpirv-LocalSizeId-06434).",
         "A VkPhysicalDeviceVulkan13Features of yours with maintenance4, given to DeviceBuilder::AddExtensionStruct (Lesson 06); "
         "the size, 32, through SetSpecialization. Four groups of 32 write the first 128 words and nothing after them.")
{
    FRG_REQUIRE_GPU();
    {
        auto probe = FRG::Test::MakeGpu();
        VkPhysicalDeviceVulkan13Features has{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &has};
        vkGetPhysicalDeviceFeatures2(probe.device.PhysicalHandle(), &features);
        FRG_REQUIRE_GPU_SUPPORT(has.maintenance4 == VK_TRUE, "this GPU has no maintenance4");
    }
    const FRG::Test::ValidationWatch watch;
    {
        VkPhysicalDeviceVulkan13Features want{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        want.maintenance4 = VK_TRUE;
        ComputeRig rig([&](DeviceBuilder& b) { b.AddExtensionStruct(&want); });
        Specialization size;
        size.entries = {{0u, 0u, 4u}};
        size.data = {32u};
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test55::k_sized_fill_comp)).SetSpecialization(size)
                            .AddDescriptorSetLayout(*rig.layout).Build(rig.kit->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        rig.Dispatch(*pipeline);
        const auto v = FRG::Test::Words(*rig.out, 256u);
        uint32_t right = 0u, after = 0u;
        for (uint32_t i = 0; i < 256u; ++i) (i < 128u ? right : after) += i < 128u ? (v[i] == i * 7u + 1u) : (v[i] != 0u);
        CHECK_MESSAGE((right == 128u && after == 0u), right << " of the first 128 words right, " << after << " written after them: "
                                                      "a group of 32 writes 4 x 32 = 128");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Build says what it built, and refuses a pipeline with no shader",
         "One line at Info for each pipeline built is what a slow start or a wrong shader is found by; a builder with no "
         "shader is a mistake to name, once, before the driver sees it.",
         "\"Compute pipeline built: SPIR-V, N words (x ms)\" for words, the file's path for a file, \"a shader module\" for "
         "a module. No shader: InvalidArgument, one Error record.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        ComputeRig rig;
        Quiet q;
        auto built = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(FRG::Test::k_fill_comp)).AddDescriptorSetLayout(*rig.layout).Build(rig.kit->gpu.device);
        REQUIRE(built);
        const std::string words = "Compute pipeline built: SPIR-V, " + std::to_string(std::size(FRG::Test::k_fill_comp)) + " words (";
        const auto records = q.sink->Records();
        const auto line = std::find_if(records.begin(), records.end(), [&](const LogRecord& r) { return r.message.find(words) == 0u; });
        REQUIRE_MESSAGE(line != records.end(), "no record begins \"" << words << "\"");
        CHECK(line->level == LogLevel::Info);
        CHECK(line->category == "ComputePipeline");
        CHECK(line->message.find(" ms)") != std::string::npos);
        // A module given, and a file: what each came from, in the same line.
        auto module = ShaderModule::Create(rig.kit->gpu.device, std::span<const uint32_t>(FRG::Test::k_fill_comp), ShaderStage::Compute);
        REQUIRE_MESSAGE(module, "ShaderModule::Create failed: " << (module ? "" : module.GetError().Detail()));
        const std::filesystem::path file = std::filesystem::temp_directory_path() / "frg_test55_log.comp.spv";
        std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(FRG::Test::k_fill_comp), sizeof FRG::Test::k_fill_comp);
        auto says = [&](ComputePipelineBuilder& b, const std::string& begins) {
            q.sink->Clear();
            auto p = b.AddDescriptorSetLayout(*rig.layout).Build(rig.kit->gpu.device);
            REQUIRE_MESSAGE(p, begins << ": Build failed: " << (p ? "" : p.GetError().Detail()));
            const auto rs = q.sink->Records();
            return std::any_of(rs.begin(), rs.end(), [&](const LogRecord& r) { return r.level == LogLevel::Info && r.message.find(begins) == 0u; });
        };
        ComputePipelineBuilder fromModule, fromFile;
        fromModule.SetShader(*module);
        fromFile.SetShader(file);
        const std::string moduleLine = "Compute pipeline built: a shader module (", fileLine = "Compute pipeline built: " + file.string() + " (";
        CHECK_MESSAGE(says(fromModule, moduleLine), "no Info record begins \"" << moduleLine << "\"");
        CHECK_MESSAGE(says(fromFile, fileLine), "no Info record begins \"" << fileLine << "\"");
        std::filesystem::remove(file);
        q.sink->Clear();
        auto none = ComputePipelineBuilder().AddDescriptorSetLayout(*rig.layout).Build(rig.kit->gpu.device);
        REQUIRE_FALSE(none);
        CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
        const auto after = q.sink->Records();
        const auto errors = std::count_if(after.begin(), after.end(), [](const LogRecord& r) { return r.level == LogLevel::Error; });
        CHECK_MESSAGE(errors == 1, errors << " Error records for one missing shader");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
