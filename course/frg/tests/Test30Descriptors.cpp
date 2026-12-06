/**
 * @file    Test30Descriptors.cpp
 * @brief   Lesson 30. Descriptor set layouts, sized pools, and an allocator that opens a new pool when one is full.
 * @details In build order: the pool arithmetic, the layout's description, its create-info and its rules, a layout on
 *          the GPU (judged by a compute shader that uses it, with a set from a raw pool, so that the layout can be
 *          tested before the allocator exists), reflection, the pipeline builder, then the allocator.
 */
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include "RawCompute.hpp"
#include <Shaders/SpirvReflection.hpp>
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <algorithm>
#include <cstring>
#include <set>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;

TEST_SUITE("L30")
{

static DescriptorBinding Binding(uint32_t index, VkDescriptorType type, uint32_t count = 1u)
{
    DescriptorBinding binding;
    binding.binding = index;
    binding.type = type;
    binding.count = count;
    binding.stages = VK_SHADER_STAGE_FRAGMENT_BIT;
    return binding;
}

FRG_TEST("One binding needs one descriptor per set",
         "The base case. A pool allocating ten sets of a layout with one "
         "uniform buffer needs ten uniform buffer descriptors.",
         "Multiply the binding's count by the number of sets.")
{
    const auto requirements = ComputePoolRequirements(
        {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)}, 10u);
    REQUIRE(requirements.size() == 1u);
    CHECK(requirements[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
    CHECK(requirements[0].count == 10u);
}

FRG_TEST("An array binding multiplies by its length",
         "A binding declared as an array of sixteen textures consumes sixteen "
         "descriptors per set, not one. This is where pools are undersized, "
         "because the binding count looks like one in the code.",
         "The binding's own count matters as much as the set count.")
{
    const auto requirements = ComputePoolRequirements(
        {Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16u)}, 4u);
    REQUIRE(requirements.size() == 1u);
    CHECK(requirements[0].count == 64u);
}

FRG_TEST("Bindings of the same type are merged into one requirement",
         "A pool wants one entry per descriptor type, not one per binding. Two "
         "uniform buffers at different bindings are two descriptors of one type.",
         "Group by type as you accumulate rather than emitting an entry per "
         "binding.")
{
    const auto requirements = ComputePoolRequirements(
        {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
         Binding(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)}, 3u);
    REQUIRE(requirements.size() == 1u);
    CHECK(requirements[0].count == 6u);
}

FRG_TEST("Different types stay separate",
         "A pool declares its capacity per type, so a uniform buffer and a "
         "sampler cannot be pooled together.",
         "Two types in, two requirements out.")
{
    const auto requirements = ComputePoolRequirements(
        {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
         Binding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)}, 2u);
    CHECK(requirements.size() == 2u);
}

FRG_TEST("Zero sets needs nothing",
         "A degenerate case that should produce an empty requirement list "
         "rather than entries with a count of zero, which Vulkan rejects.",
         "Decide whether you emit zero-count entries. Vulkan does not accept "
         "them, so the answer is no.")
{
    const auto requirements = ComputePoolRequirements(
        {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)}, 0u);
    for (const auto& requirement : requirements) {
        CHECK(requirement.count > 0u);
    }
}

FRG_TEST("No bindings needs nothing",
         "An empty layout is legal, if unusual, and must not produce a pool "
         "with a single zero-sized entry.",
         "Empty in, empty out.")
{
    CHECK(ComputePoolRequirements({}, 10u).empty());
}

FRG_TEST("A large bindless array is sized correctly",
         "The bindless case: one binding holding every texture in the scene. "
         "Undersize this and allocation fails during a level load, which is a "
         "bad moment to discover it.",
         "Nothing special, but worth checking that a large count does not "
         "overflow anything on the way.")
{
    const auto requirements = ComputePoolRequirements(
        {Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 16384u)}, 2u);
    REQUIRE(requirements.size() == 1u);
    CHECK(requirements[0].count == 32768u);
}


static VkSampler FakeSampler(uintptr_t n) { return reinterpret_cast<VkSampler>(n); }

FRG_TEST("A set layout builder declares bindings, their flags and samplers, and the set layout's flags",
         "SetBindingFlags and SetImmutableSamplers change the binding added last; the layout's own flags, your "
         "structures and a name for the debugger go with it. A Set function before any binding is a bug.",
         "One DescriptorBinding per AddBinding; the Set functions reach it through Last(), which asserts when there is none.")
{
    VkMutableDescriptorTypeCreateInfoEXT mutableTypes{};  mutableTypes.sType = VK_STRUCTURE_TYPE_MUTABLE_DESCRIPTOR_TYPE_CREATE_INFO_EXT;
    const auto b = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
        .AddBinding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 2u).SetImmutableSamplers({FakeSampler(1), FakeSampler(2)})
        .AddBinding(2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT, 4096u)
        .SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).AddExtensionStruct(&mutableTypes).SetDebugName("materials");
    const auto& d = b.Desc();
    REQUIRE(d.bindings.size() == 3u);
    CHECK(d.bindings[0].binding == 0u);
    CHECK(d.bindings[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
    CHECK(d.bindings[0].stages == VK_SHADER_STAGE_VERTEX_BIT);
    CHECK(d.bindings[0].count == 1u);
    CHECK(d.bindings[1].immutableSamplers.size() == 2u);
    CHECK(d.bindings[2].count == 4096u);
    CHECK(d.bindings[0].flags == 0u);
    CHECK(d.bindings[2].flags == (VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT));
    CHECK(d.flags == VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT);
    CHECK(d.extensionStructs == std::vector<void*>{&mutableTypes});
    CHECK(d.debugName == "materials");
    FRG::Test::ExpectAssertions expect;
    (void)DescriptorSetLayoutBuilder().SetBindingFlags(0u);
    (void)DescriptorSetLayoutBuilder().SetImmutableSamplers({FakeSampler(1)});
    CHECK(expect.Count() == 2);
}

FRG_TEST("The set layout's create-info carries every binding, and binding flags only when there are some",
         "Immutable samplers are pointed at. When any binding has flags, a binding-flags structure with one entry "
         "per binding is chained first and your structures follow; when none has, your structures come first.",
         "Fill the assembly's arrays, then decide what info.pNext points at.")
{
    VkMutableDescriptorTypeCreateInfoEXT mine{};  mine.sType = VK_STRUCTURE_TYPE_MUTABLE_DESCRIPTOR_TYPE_CREATE_INFO_EXT;
    DescriptorSetLayoutDesc d;
    d.bindings = {DescriptorBinding{0u, VK_DESCRIPTOR_TYPE_SAMPLER, 1u, VK_SHADER_STAGE_FRAGMENT_BIT},
                  DescriptorBinding{3u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 64u, VK_SHADER_STAGE_FRAGMENT_BIT}};
    d.bindings[0].immutableSamplers = {FakeSampler(9)};
    d.extensionStructs = {&mine};
    DescriptorSetLayoutAssembly plain;
    AssembleDescriptorSetLayout(d, plain);
    CHECK(plain.info.bindingCount == 2u);
    CHECK(plain.info.pBindings[1].binding == 3u);
    CHECK(plain.info.pBindings[1].descriptorCount == 64u);
    REQUIRE(plain.info.pBindings[0].pImmutableSamplers != nullptr);      // report it, rather than crash on it
    CHECK(plain.info.pBindings[0].pImmutableSamplers[0] == FakeSampler(9));
    CHECK(plain.info.pBindings[1].pImmutableSamplers == nullptr);
    CHECK(plain.info.pNext == &mine);
    d.bindings[1].flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    DescriptorSetLayoutAssembly flagged;
    AssembleDescriptorSetLayout(d, flagged);
    REQUIRE(flagged.info.pNext == &flagged.flagsInfo);
    CHECK(flagged.flagsInfo.bindingCount == 2u);
    CHECK(flagged.flagsInfo.pBindingFlags[0] == 0u);
    CHECK(flagged.flagsInfo.pBindingFlags[1] == VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);
    CHECK(flagged.flagsInfo.pNext == &mine);
}

FRG_TEST("A set layout's rules are checked before Vulkan sees it",
         "A binding number used twice; immutable samplers that do not match; a variable count that is not on "
         "the highest-numbered binding; update-after-bind without the pool flag. Each named on its own.",
         "One message per rule broken, each with its VUID; none for a layout that keeps every rule.")
{
    const auto has = [](const std::vector<std::string>& v, const char* text) {
        return std::any_of(v.begin(), v.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; }); };
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u).AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Validate(), "declared twice"));
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLER, 1u, 2u).SetImmutableSamplers({FakeSampler(1)}).Validate(), "has 1 for 2"));
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u).SetImmutableSamplers({FakeSampler(1)}).Validate(), "takes no sampler"));
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, 8u).SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT)
                  .AddBinding(1u, VK_DESCRIPTOR_TYPE_SAMPLER, 1u).Validate(), "not the highest-numbered"));
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u).SetBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT).Validate(), "lacks UPDATE_AFTER_BIND_POOL"));
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u).AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Validate(), "00279"));
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u).SetBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT).Validate(), "03000"));
    // The binding numbers decide, not the order added: the variable count on binding 5, added before binding 2, is on the
    // highest binding; on binding 2, added after binding 5, it is not.
    CHECK(DescriptorSetLayoutBuilder().AddBinding(5u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, 8u).SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT)
              .AddBinding(2u, VK_DESCRIPTOR_TYPE_SAMPLER, 1u).Validate().empty());
    CHECK(has(DescriptorSetLayoutBuilder().AddBinding(5u, VK_DESCRIPTOR_TYPE_SAMPLER, 1u)
                  .AddBinding(2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, 8u).SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT).Validate(), "not the highest-numbered"));
    // A layout that keeps every rule: one immutable sampler per descriptor, the variable count on the highest binding,
    // update-after-bind with the pool flag.
    const auto good = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, 2u).SetImmutableSamplers({FakeSampler(1), FakeSampler(2)})
        .AddBinding(5u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, 64u)
        .SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT);
    CHECK_MESSAGE(good.Validate().empty(), "a layout that keeps every rule got " << good.Validate().size() << " messages");
}

// ------------------------------------------------------------------ layouts on the GPU, judged by the shader using them

namespace {
constexpr uint32_t kCount = 256u;   // four groups of 64
Buffer OutputBuffer(FRG::Test::Kit& kit)
{
    Buffer b = FRG::Test::MakeBuffer(kit, kCount * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    std::memset(b.MappedData(), 0, kCount * 4u);
    return b;
}
bool Filled(const Buffer& b)
{
    const auto v = FRG::Test::Words(b, kCount);
    for (uint32_t i = 0; i < kCount; ++i) if (v[i] != i * 7u + 1u) return false;
    return true;
}
// One set from a pool made by hand: the layout is tested before the engine's allocator exists (Step 18).
struct RawSet final
{
    VkDevice device{VK_NULL_HANDLE};
    VkDescriptorPool pool{VK_NULL_HANDLE};
    VkDescriptorSet set{VK_NULL_HANDLE};
    RawSet(VkDevice d, VkDescriptorSetLayout layout) : device(d)
    {
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u};
        VkDescriptorPoolCreateInfo pi{};
        pi.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO; pi.maxSets = 1u; pi.poolSizeCount = 1u; pi.pPoolSizes = &size;
        REQUIRE(vkCreateDescriptorPool(d, &pi, nullptr, &pool) == VK_SUCCESS);
        VkDescriptorSetAllocateInfo ai{};
        ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO; ai.descriptorPool = pool; ai.descriptorSetCount = 1u; ai.pSetLayouts = &layout;
        REQUIRE(vkAllocateDescriptorSets(d, &ai, &set) == VK_SUCCESS);
    }
    RawSet(const RawSet&) = delete;
    RawSet& operator=(const RawSet&) = delete;
    ~RawSet() { vkDestroyDescriptorPool(device, pool, nullptr); }
};
} // namespace

FRG_TEST("A set layout is made that a shader can really use",
         "A descriptor set layout is a promise to the shader: this binding, this type, these stages. One that disagrees "
         "with the shader is reported when the pipeline is made (Lesson 30, Step 3), and the shader is the judge here: "
         "it fills a buffer through a set of the layout.",
         "A validation error at the pipeline naming a descriptor means the layout's binding, type or stages differ from "
         "the shader's: binding 0, a storage buffer, the compute stage. Bindings() empty or different: Build did not keep "
         "the description's bindings.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .SetDebugName("fill").Build(kit->gpu.device);
        REQUIRE_MESSAGE(layout, "no layout: " << (layout ? "" : layout.GetError().Detail()));
        CHECK(layout->Handle() != VK_NULL_HANDLE);
        REQUIRE(layout->Bindings().size() == 1u);
        CHECK(layout->Bindings()[0].type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        const RawSet set(kit->gpu.device.Handle(), layout->Handle());
        const Buffer out = OutputBuffer(*kit);
        FRG::Test::RawWriteBuffer(kit->gpu.device.Handle(), set.set, 0u, out.Handle());
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_fill_comp, layout->Handle());
        compute.Dispatch(*kit, set.set, kCount / 64u);
        CHECK_MESSAGE(Filled(out), "the shader did not fill the buffer through the set");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Build refuses a set layout that breaks a rule, before Vulkan sees it",
         "ValidateDescriptorSetLayout's messages are of no use unless Build reads them: a binding declared twice is "
         "invalid Vulkan (VUID 00279), and a driver may make the layout anyway.",
         "Made: Build does not call ValidateDescriptorSetLayout first. Refused, but not InvalidArgument, or without the "
         "message: return the rules' messages in the error.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto twice = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                         .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        REQUIRE_MESSAGE(!twice, "Build made a layout with binding 0 declared twice");
        CHECK(twice.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(twice.GetError().Detail().find("declared twice") != std::string::npos);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A set layout reflected from the shader is the one the shader needs",
         "Reflection keeps the layout from drifting away from the shader - the binding renumbered in the GLSL and not in "
         "the C++.",
         "A dispatch that fails, or a validation error naming a binding, means AddFromReflection took the wrong set's "
         "bindings, or lost a binding's type, count or stages: every reflected descriptor of the set asked for, as declared.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto reflected = ReflectSpirv(FRG::Test::k_fill_comp);
        REQUIRE(reflected);
        auto layout = DescriptorSetLayoutBuilder().AddFromReflection(*reflected, 0u).Build(kit->gpu.device);
        REQUIRE_MESSAGE(layout, "no layout from reflection: " << (layout ? "" : layout.GetError().Detail()));
        REQUIRE_MESSAGE(layout->Bindings().size() == 1u, layout->Bindings().size() << " bindings; the shader declares one");
        CHECK(layout->Bindings()[0].stages == VK_SHADER_STAGE_COMPUTE_BIT);
        CHECK(DescriptorSetLayoutBuilder().AddFromReflection(*reflected, 1u).Desc().bindings.empty());   // set 1: nothing there
        const RawSet set(kit->gpu.device.Handle(), layout->Handle());
        const Buffer out = OutputBuffer(*kit);
        FRG::Test::RawWriteBuffer(kit->gpu.device.Handle(), set.set, 0u, out.Handle());
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_fill_comp, layout->Handle());
        compute.Dispatch(*kit, set.set, kCount / 64u);
        CHECK(Filled(out));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A binding two stages declare becomes one binding with both stages",
         "A vertex and a fragment shader that both read binding 0 need one binding visible to both: Vulkan allows a "
         "binding number once per layout (VUID 00279).",
         "Two bindings with the same number: AddFromReflection added the second stage's as a new one, instead of ORing "
         "its stage into the binding already there.")
{
    ReflectionResult vertex;
    vertex.stage = ShaderStage::Vertex;
    ReflectedBinding camera;
    camera.set = 0u; camera.binding = 0u; camera.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; camera.count = 1u;
    vertex.bindings.push_back(camera);
    ReflectionResult fragment = vertex;
    fragment.stage = ShaderStage::Fragment;
    ReflectedBinding albedo;
    albedo.set = 0u; albedo.binding = 1u; albedo.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; albedo.count = 3u;   // an array of 3
    fragment.bindings.push_back(albedo);
    const auto d = DescriptorSetLayoutBuilder().AddFromReflection(vertex, 0u).AddFromReflection(fragment, 0u).Desc();
    REQUIRE(d.bindings.size() == 2u);
    CHECK(d.bindings[0].stages == (VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT));
    CHECK(d.bindings[1].stages == VK_SHADER_STAGE_FRAGMENT_BIT);
    CHECK_MESSAGE(d.bindings[1].count == 3u, "the fragment shader's array of 3 became a binding of " << d.bindings[1].count);
}

FRG_TEST("A pipeline builder takes the engine's set layout and a raw one",
         "A pipeline's set layouts are usually the engine's own objects, sometimes a handle from elsewhere; both reach "
         "the pipeline layout, in the order added: that order is the set numbers.",
         "A missing handle means AddDescriptorSetLayout did not take the layout's Handle(); a wrong order, that it did not "
         "append.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
    REQUIRE(layout);
    const VkDescriptorSetLayout raw = reinterpret_cast<VkDescriptorSetLayout>(uintptr_t{0x42});   // never used, only stored
    GraphicsPipelineBuilder b;
    b.AddDescriptorSetLayout(*layout).AddDescriptorSetLayout(raw);
    CHECK(b.Desc().setLayouts == std::vector<VkDescriptorSetLayout>{layout->Handle(), raw});
}

FRG_TEST("Pools are sized per set, times the sets in each pool",
         "The defaults cover the common types; setting your own replaces them, and a type set twice is set, not "
         "added. Zero sets per pool is a bug.",
         "Each per-set count times setsPerPool; the first SetDescriptorsPerSet clears the defaults. AddExtensionStruct "
         "keeps the pointer, for vkCreateDescriptorPool's pNext.")
{
    const auto defaults = MakeDescriptorPoolSizes(DescriptorPoolDesc{});
    CHECK_FALSE(defaults.empty());
    const auto b = DescriptorAllocatorBuilder().SetSetsPerPool(10u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3u)
        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2u)
        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_SAMPLER, 0u)                // none: no pool size of 0 (VUID 00302)
        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT);
    const auto sizes = MakeDescriptorPoolSizes(b.Desc());
    REQUIRE_MESSAGE(sizes.size() == 2u, sizes.size() << " pool sizes; a type of 0 descriptors gets none");
    CHECK(sizes[0].type == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    CHECK(sizes[0].descriptorCount == 20u);
    CHECK(sizes[1].descriptorCount == 10u);
    CHECK(b.Desc().flags == VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT);
    VkDescriptorPoolInlineUniformBlockCreateInfo extra{};
    CHECK(DescriptorAllocatorBuilder().AddExtensionStruct(&extra).Desc().extensionStructs == std::vector<void*>{&extra});
    FRG::Test::ExpectAssertions expect;
    const auto zero = DescriptorAllocatorBuilder().SetSetsPerPool(0u);
    CHECK(expect.Count() == 1);
    CHECK_MESSAGE(zero.Desc().setsPerPool == 256u, "SetSetsPerPool(0) left " << zero.Desc().setsPerPool << " sets per pool; it changes nothing");
}

FRG_TEST("The allocator hands out more sets than one pool holds",
         "A scene's material count is not known when the pool is sized. The allocator's job is to make another pool when "
         "one runs out - and Lesson 30's measured note is why it cannot wait for the driver to say so: lavapipe said yes "
         "to a pool with no room left.",
         "Too few pools (on a driver that refuses, a failed allocation) means a new pool was not made when the current "
         "one's own count ran out: count sets per pool yourself, and open a new pool at the limit.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(kit->gpu.device);
        REQUIRE((layout && sets));
        auto unused = DescriptorAllocator::Create(kit->gpu.device);   // made directly, with the default sizes: no pool until a set is asked for
        REQUIRE(unused);
        CHECK_MESSAGE(unused->PoolCount() == 0u, "an allocator no set was asked of has " << unused->PoolCount() << " pools");
        DescriptorPoolDesc none;
        none.setsPerPool = 0u;
        auto refused = DescriptorAllocator::Create(kit->gpu.device, none);   // a pool of 0 sets would hold nothing
        REQUIRE_MESSAGE(!refused, "Create took a description of 0 sets per pool");
        CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
        std::set<VkDescriptorSet> made;
        for (int i = 0; i < 7; ++i) {
            auto s = sets->Allocate(*layout);
            REQUIRE_MESSAGE(s, "allocation " << i << " failed with pools of two: " << (s ? "" : s.GetError().Detail()));
            made.insert(*s);
        }
        CHECK_MESSAGE(made.size() == 7u, "seven allocations gave " << made.size() << " distinct sets");
        // By the allocator's own count, not the driver's: lavapipe hands out sets past a pool's maxSets without a word.
        CHECK_MESSAGE(sets->PoolCount() == 4u, "seven sets from pools of two need four pools; there are " << sets->PoolCount()
                      << " - a pool was filled past its maxSets because the driver did not refuse");
        // The last one works: written, and used.
        const Buffer out = OutputBuffer(*kit);
        const VkDescriptorSet last = *made.rbegin();
        FRG::Test::RawWriteBuffer(kit->gpu.device.Handle(), last, 0u, out.Handle());
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_fill_comp, layout->Handle());
        compute.Dispatch(*kit, last, kCount / 64u);
        CHECK(Filled(out));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A pool is full when its descriptors run out, not only its sets",
         "A layout with two buffers takes two of a pool's buffer descriptors. Counting sets alone, a pool sized for ten "
         "one-buffer sets is asked for six two-buffer sets, twelve buffers of its ten: past its budget, which the course's test "
         "machine hands out without a word and another driver may refuse.",
         "Too few pools means only sets were counted: add up each layout's descriptors by type, compare with what the pool "
         "was made with - setsPerPool times descriptorsPerSet - and open a new pool when the next set would not fit.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto two = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                       .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(10u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(kit->gpu.device);
        REQUIRE((two && sets));
        for (int i = 0; i < 6; ++i) REQUIRE(sets->Allocate(*two));
        CHECK_MESSAGE(sets->PoolCount() == 2u, "six two-buffer sets from pools of ten buffers need two pools; there are " << sets->PoolCount());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A set no pool could hold is refused, naming the type",
         "A layout of two storage buffers from pools made for one per set can never fit: a new pool would be just as "
         "small. Opening pool after pool would never end; the allocator says what to raise.",
         "Made, or a loop: compare one set's needs with what a whole pool holds before opening a pool. Refused without "
         "the type or SetDescriptorsPerSet in the message: whoever reads it needs both.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto two = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                       .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(kit->gpu.device);
        REQUIRE((two && sets));
        auto refused = sets->Allocate(*two);
        REQUIRE_MESSAGE(!refused, "a set of two storage buffers came from pools of one");
        CHECK(refused.GetError().Code() == ErrorCode::OutOfMemory);
        CHECK(refused.GetError().Detail().find("storage buffer") != std::string::npos);
        CHECK(refused.GetError().Detail().find("SetDescriptorsPerSet") != std::string::npos);
        CHECK_MESSAGE(sets->PoolCount() <= 1u, "the allocator opened " << sets->PoolCount() << " pools for a set none could hold");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ResetPools gives every set back at once",
         "Per-frame sets are allocated fresh each frame and thrown away together: resetting the pools is how, and far "
         "cheaper than freeing sets one by one.",
         "vkResetDescriptorPool on every pool, and every count back to zero. Too many pools afterwards: the counts were "
         "not reset with the pools. A validation error: a pool was reset while a set from it was still in use (00313).")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(kit->gpu.device);
        REQUIRE((layout && sets));
        for (int round = 0; round < 3; ++round) {
            for (int i = 0; i < 5; ++i) REQUIRE(sets->Allocate(*layout));
            sets->ResetPools();
        }
        CHECK_MESSAGE(sets->PoolCount() == 3u, "three rounds of five sets from pools of two, reset between, left " << sets->PoolCount()
                      << " pools - the pools were reset but the allocator's own counts were not, so it kept opening new ones");
        auto again = sets->Allocate(*layout);
        REQUIRE(again);
        const Buffer out = OutputBuffer(*kit);
        FRG::Test::RawWriteBuffer(kit->gpu.device.Handle(), *again, 0u, out.Handle());
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_fill_comp, layout->Handle());
        compute.Dispatch(*kit, *again, kCount / 64u);
        CHECK(Filled(out));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
