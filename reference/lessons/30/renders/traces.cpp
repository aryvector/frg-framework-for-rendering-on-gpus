// Lesson 30's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 30 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src). The byhand_ traces check the further cases, the By-hand answers and the
// numbers in the text. The GPU traces make a device on the course's GPU (lavapipe) through FRG's own Instance and
// Device, with the validation layer on and FRG's own messenger, which logs what the layer reports and lets the call go
// on: "in an app", as the page says.
#include <Core/Log.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Descriptors;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using namespace FRG::Shaders;

// Unbuffered: a wrong version run with every CHECK on (the bite test) still shows what it failed if it then crashes.
static const int kUnbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

static bool Has(const std::vector<std::string>& m, const char* text)
{
    for (const auto& s : m) if (s.find(text) != std::string::npos) return true;
    return false;
}
static VkSampler FakeSampler(uintptr_t n) { return reinterpret_cast<VkSampler>(n); }
static uint32_t Count(const std::vector<PoolRequirement>& r, VkDescriptorType t)
{
    for (const auto& x : r) if (x.type == t) return x.count;
    return 0u;
}

// Assertions counted, as the tests' ExpectAssertions does: a handler that returns, so the program carries on.
struct Asserts
{
    std::vector<std::string> messages;
    Asserts() { SetAssertHandler([this](const AssertionInfo& a) { messages.push_back(a.message); }); }
    ~Asserts() { SetAssertHandler(nullptr); }
};

// ---- a device on the course's GPU, as Lesson 10 makes one; FRG's messenger logs and counts each validation error
struct Gpu
{
    Instance instance;   // first: destroyed last
    Device   device;
};
static std::unique_ptr<Gpu> MakeGpu()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 30 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    return std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value()});
}
static Gpu& TheGpu() { static std::unique_ptr<Gpu> gpu = MakeGpu(); return *gpu; }

// =====================================================================================================================
// Step 10
TRACE(step10)
{
    DescriptorBinding camera;                                   // camera: binding 0, count 1, no type yet
    CHECK(camera.binding == 0u && camera.count == 1u && camera.type == VK_DESCRIPTOR_TYPE_MAX_ENUM);
    camera.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;            // camera: one uniform buffer, at binding 0
    DescriptorBinding textures;
    textures.binding = 1u;
    textures.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    textures.count = 16u;                                       // textures: an array of 16, at binding 1
    std::vector<PoolRequirement> need = ComputePoolRequirements({camera, textures}, 4u);
                                                                // need: {UNIFORM_BUFFER, 4}, {COMBINED_IMAGE_SAMPLER, 64}
    CHECK(need.size() == 2u && need[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER && need[0].count == 4u &&
          need[1].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER && need[1].count == 64u);
    WRONG("req_count_forgotten", need.size() == 2u && need[0].count == 4u && need[1].count == 4u);
}
TRACE(byhand_step10)
{
    DescriptorBinding camera; camera.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    DescriptorBinding second = camera; second.binding = 1u;
    const auto ten = ComputePoolRequirements({camera}, 10u);
    CHECK(ten.size() == 1u && ten[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER && ten[0].count == 10u);
    WRONG("req_sets_forgotten", ten.size() == 1u && ten[0].count == 1u);
    const auto merged = ComputePoolRequirements({camera, second}, 3u);
    CHECK(merged.size() == 1u && merged[0].count == 6u);
    WRONG("req_per_binding", merged.size() == 2u && merged[0].count == 3u && merged[1].count == 3u &&
                             merged[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER && merged[1].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
    const auto zero = ComputePoolRequirements({camera}, 0u);
    CHECK(zero.empty());
    WRONG("req_zero_kept", zero.size() == 1u && zero[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER && zero[0].count == 0u);
    CHECK(ComputePoolRequirements({}, 10u).empty());
    WRONG("req_empty_entry", ComputePoolRequirements({}, 10u).size() == 1u);
    DescriptorBinding big; big.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; big.count = 16384u;
    const auto bindless = ComputePoolRequirements({big}, 2u);
    CHECK(bindless.size() == 1u && bindless[0].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER && bindless[0].count == 32768u);
    DescriptorBinding runtime; runtime.binding = 1u; runtime.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; runtime.count = 0u;
    const auto withZero = ComputePoolRequirements({camera, runtime}, 4u);
    CHECK(withZero.size() == 1u && withZero[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER && withZero[0].count == 4u);
}

// =====================================================================================================================
// Step 11
TRACE(step11)
{
    DescriptorSetLayoutBuilder b;                                     // b.Desc(): no bindings, flags 0, no name
    CHECK(b.Desc().bindings.empty() && b.Desc().flags == 0u && b.Desc().debugName.empty());
    b.AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT);
                                                                      // bindings[0]: number 0, UNIFORM_BUFFER, stages VERTEX, count 1
    CHECK(b.Desc().bindings.size() == 1u && b.Desc().bindings[0].binding == 0u && b.Desc().bindings[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER &&
          b.Desc().bindings[0].stages == VK_SHADER_STAGE_VERTEX_BIT && b.Desc().bindings[0].count == 1u);
    WRONG("stages_dropped", b.Desc().bindings.size() == 1u && b.Desc().bindings[0].stages == 0u);
    b.AddBinding(2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT, 4096u);
                                                                      // bindings[1]: number 2, SAMPLED_IMAGE, stages FRAGMENT, count 4096
    CHECK(b.Desc().bindings.size() == 2u && b.Desc().bindings[1].binding == 2u && b.Desc().bindings[1].type == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE &&
          b.Desc().bindings[1].stages == VK_SHADER_STAGE_FRAGMENT_BIT && b.Desc().bindings[1].count == 4096u);
    WRONG("add_braces", b.Desc().bindings[1].count == 16u && b.Desc().bindings[1].stages == 4096u && VK_SHADER_STAGE_FRAGMENT_BIT == 16);
    b.SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);     // bindings[1].flags: PARTIALLY_BOUND   bindings[0].flags: 0
    CHECK(b.Desc().bindings[1].flags == VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT && b.Desc().bindings[0].flags == 0u);
    WRONG("set_flags_first", b.Desc().bindings[0].flags == VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT && b.Desc().bindings[1].flags == 0u);
    b.AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).SetDebugName("materials");
                                                                      // flags: UPDATE_AFTER_BIND_POOL   debugName: "materials"
    CHECK(b.Desc().flags == VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT && b.Desc().debugName == "materials");
    WRONG("name_lost", b.Desc().flags == VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT && b.Desc().debugName.empty());
}
TRACE(byhand_step11)
{
    const VkSampler s1 = FakeSampler(1), s2 = FakeSampler(2);
    DescriptorSetLayoutBuilder a;
    a.AddBinding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, 2u).SetImmutableSamplers({s1, s2});
    CHECK(a.Desc().bindings[0].immutableSamplers == (std::vector<VkSampler>{s1, s2}));
    WRONG("samplers_dropped", a.Desc().bindings[0].immutableSamplers.empty());
    {
        Asserts asserts;
        DescriptorSetLayoutBuilder none;
        none.SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);
        CHECK(asserts.messages.size() == 1u && asserts.messages[0] == "SetBindingFlags called before any AddBinding" && none.Desc().bindings.empty());
        WRONG("last_no_assert", asserts.messages.empty() && none.Desc().bindings.empty());
        none.SetImmutableSamplers({s1});
        CHECK(asserts.messages.size() == 2u && asserts.messages[1] == "SetImmutableSamplers called before any AddBinding" && none.Desc().bindings.empty());
    }
    DescriptorSetLayoutBuilder f;
    f.AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT);
    CHECK(f.Desc().flags == (VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT | VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT));
    WRONG("addflags_replace", f.Desc().flags == VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT);
    VkMutableDescriptorTypeCreateInfoEXT mine{};
    mine.sType = VK_STRUCTURE_TYPE_MUTABLE_DESCRIPTOR_TYPE_CREATE_INFO_EXT;
    DescriptorSetLayoutBuilder e;
    e.AddExtensionStruct(&mine);
    CHECK(e.Desc().extensionStructs == std::vector<void*>{&mine});
    WRONG("ext_dropped", e.Desc().extensionStructs.empty());
}

// =====================================================================================================================
// Step 12
TRACE(step12)
{
    const VkSampler s = FakeSampler(9);                                                       //~
    DescriptorSetLayoutBuilder b;
    b.AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).SetImmutableSamplers({s});
    b.AddBinding(3u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT, 64u);
    DescriptorSetLayoutAssembly plain;
    AssembleDescriptorSetLayout(b.Desc(), plain);   // plain.info: bindingCount 2, pBindings plain.bindings.data(), pNext null
                                                    // plain.bindings[0].pImmutableSamplers: points at s
                                                    // plain.bindings[1]: binding 3, count 64, pImmutableSamplers null
    CHECK(plain.info.sType == VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO && plain.info.bindingCount == 2u &&
          plain.info.pBindings == plain.bindings.data() && plain.info.pNext == nullptr);
    CHECK(plain.bindings[0].pImmutableSamplers != nullptr && plain.bindings[0].pImmutableSamplers[0] == s);
    WRONG("samplers_null", plain.bindings[0].pImmutableSamplers == nullptr);
    CHECK(plain.bindings[1].binding == 3u && plain.bindings[1].descriptorCount == 64u && plain.bindings[1].pImmutableSamplers == nullptr);
    CHECK(plain.bindings[1].descriptorType == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE && plain.bindings[1].stageFlags == VK_SHADER_STAGE_FRAGMENT_BIT);
    WRONG("always_chain", plain.info.pNext == &plain.flagsInfo);
    WRONG("data_always", plain.bindings[1].pImmutableSamplers == nullptr);
    b.SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);          // binding 3: PARTIALLY_BOUND
    DescriptorSetLayoutAssembly flagged;
    AssembleDescriptorSetLayout(b.Desc(), flagged); // flagged.info.pNext: &flagged.flagsInfo
                                                    // flagged.flagsInfo: bindingCount 2, flags 0 and PARTIALLY_BOUND, pNext null
    CHECK(flagged.info.pNext == &flagged.flagsInfo && flagged.flagsInfo.sType == VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO);
    WRONG("never_chain", flagged.info.pNext == nullptr);
    CHECK(flagged.flagsInfo.bindingCount == 2u && flagged.flagsInfo.pBindingFlags[0] == 0u &&
          flagged.flagsInfo.pBindingFlags[1] == VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT && flagged.flagsInfo.pNext == nullptr);
    WRONG("flags_only_some", flagged.flagsInfo.bindingCount == 1u && flagged.flagsInfo.pBindingFlags[0] == VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);
}
TRACE(byhand_step12)
{
    const VkSampler s = FakeSampler(9);
    VkMutableDescriptorTypeCreateInfoEXT mine{};
    mine.sType = VK_STRUCTURE_TYPE_MUTABLE_DESCRIPTOR_TYPE_CREATE_INFO_EXT;
    DescriptorSetLayoutBuilder b;
    b.AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).SetImmutableSamplers({s});
    b.AddBinding(3u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT, 64u);
    b.AddExtensionStruct(&mine);
    DescriptorSetLayoutAssembly plain;
    AssembleDescriptorSetLayout(b.Desc(), plain);
    CHECK(plain.info.pNext == &mine);
    WRONG("always_chain", plain.info.pNext == &plain.flagsInfo && plain.flagsInfo.pNext == &mine);
    b.SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT);
    DescriptorSetLayoutAssembly flagged;
    AssembleDescriptorSetLayout(b.Desc(), flagged);
    CHECK(flagged.info.pNext == &flagged.flagsInfo && flagged.flagsInfo.pNext == &mine);
    WRONG("chain_lost", flagged.info.pNext == &flagged.flagsInfo && flagged.flagsInfo.pNext == nullptr);
    // the set layout's flags
    b.AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT);
    DescriptorSetLayoutAssembly withFlags;
    AssembleDescriptorSetLayout(b.Desc(), withFlags);
    CHECK(withFlags.info.flags == VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT);
    WRONG("layout_flags_left_out", withFlags.info.flags == 0u);
    // plain assembled again, from the flagged description: emptied first
    AssembleDescriptorSetLayout(b.Desc(), plain);
    CHECK(plain.bindings.size() == 2u && plain.bindingFlags.size() == 2u && plain.info.bindingCount == 2u);
    WRONG("not_cleared", plain.bindings.size() == 4u && plain.bindingFlags.size() == 4u && plain.bindings[0].binding == 0u && plain.bindings[2].binding == 0u);
}

// =====================================================================================================================
// Step 13
TRACE(step13)
{
    DescriptorSetLayoutBuilder twice;
    twice.AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
         .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);   // two bindings, both numbered 0
    CHECK(twice.Desc().bindings.size() == 2u && twice.Desc().bindings[1].binding == 0u);
    std::vector<std::string> m = twice.Validate();
              // m: one message, "binding 0 is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)"
    CHECK(m.size() == 1u && m[0] == "binding 0 is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)");
    WRONG("twice_from_zero", m.size() == 4u);
}
TRACE(byhand_step13)
{
    const VkSampler s = FakeSampler(1);
    const VkShaderStageFlags F = VK_SHADER_STAGE_FRAGMENT_BIT;
    using V = std::vector<std::string>;
    const V noSampler = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, F).SetImmutableSamplers({s}).Validate();
    CHECK(noSampler == V{"binding 0 has immutable samplers but its type takes no sampler: Vulkan would ignore them"});
    const V oneForTwo = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLER, F, 2u).SetImmutableSamplers({s}).Validate();
    CHECK(oneForTwo == V{"binding 0 needs one immutable sampler per descriptor, and has 1 for 2 (VUID-VkDescriptorSetLayoutBinding-descriptorType-00282)"});
    const V notHighest = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, F, 8u)
        .SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT).AddBinding(1u, VK_DESCRIPTOR_TYPE_SAMPLER, F).Validate();
    CHECK(notHighest == V{"binding 0 has a variable descriptor count but is not the highest-numbered binding (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-pBindingFlags-03004)"});
    DescriptorSetLayoutBuilder uab;
    uab.AddBinding(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, F).SetBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT);
    CHECK(uab.Validate() == V{"binding 0 is update-after-bind but the layout lacks UPDATE_AFTER_BIND_POOL (VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)"});
    uab.AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT);
    CHECK(uab.Validate().empty());
    // the order added: binding 5 first and variable, then 2: none; binding 2 variable after 5: a message for binding 2
    const V fiveFirst = DescriptorSetLayoutBuilder().AddBinding(5u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, F, 8u)
        .SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT).AddBinding(2u, VK_DESCRIPTOR_TYPE_SAMPLER, F).Validate();
    CHECK(fiveFirst.empty());
    WRONG("twice_from_zero", fiveFirst.size() == 2u && Has(fiveFirst, "binding 5 is declared twice") && Has(fiveFirst, "binding 2 is declared twice"));
    WRONG("highest_last", fiveFirst.size() == 1u && Has(fiveFirst, "binding 5 has a variable descriptor count but is not the highest-numbered"));
    const V twoLast = DescriptorSetLayoutBuilder().AddBinding(5u, VK_DESCRIPTOR_TYPE_SAMPLER, F)
        .AddBinding(2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, F, 8u).SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT).Validate();
    CHECK(twoLast == V{"binding 2 has a variable descriptor count but is not the highest-numbered binding (VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo-pBindingFlags-03004)"});
    WRONG("highest_last", twoLast.empty());
    WRONG("name_by_index", twoLast.size() == 1u && twoLast[0].rfind("binding 1 has a variable descriptor count", 0) == 0);
    const V good = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, F, 2u).SetImmutableSamplers({s, FakeSampler(2)})
        .AddBinding(5u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, F, 64u)
        .SetBindingFlags(VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).Validate();
    CHECK(good.empty());
    const V two = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).SetBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT).Validate();
    CHECK(two.size() == 2u && Has(two, "declared twice") && Has(two, "lacks UPDATE_AFTER_BIND_POOL"));
}

// =====================================================================================================================
// Step 14
TRACE(step14)
{
    const std::unique_ptr<Gpu> own = MakeGpu();                                               //~
    const Device& device = own->device;                                                       //~
    const uint64_t before = ValidationErrorsOnThisThread();                                   //~
    Result<DescriptorSetLayout> fill = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
        .SetDebugName("fill").Build(device);
                        // fill: a set layout; fill->Handle() not null; fill->Bindings(): one, binding 0, STORAGE_BUFFER
    CHECK(fill.HasValue() && fill->Handle() != VK_NULL_HANDLE && fill->Bindings().size() == 1u &&
          fill->Bindings()[0].binding == 0u && fill->Bindings()[0].type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    WRONG("bindings_not_kept", fill.HasValue() && fill->Bindings().empty());
    Result<DescriptorSetLayout> twice = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
        .Build(device);
                        // twice: no set layout; InvalidArgument, "the descriptor set layout is not valid:\n
                        //   binding 0 is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)"
                        // the validation layer: nothing, because Vulkan never saw it
    CHECK(!twice.HasValue() && twice.GetError().Code() == ErrorCode::InvalidArgument &&
          twice.GetError().Detail() == "the descriptor set layout is not valid:\n  binding 0 is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)");
    CHECK(ValidationErrorsOnThisThread() == before);
    // in an app (FRG's messenger): the driver makes it, and the layer reports 00279   //~
    WRONG("no_validate", twice.HasValue() && ValidationErrorsOnThisThread() - before == 1u &&
                         LastValidationErrorOnThisThread().find("VUID-VkDescriptorSetLayoutCreateInfo-binding-00279") != std::string::npos);
    WRONG("messages_left_out", !twice.HasValue() && twice.GetError().Detail().find("declared twice") == std::string::npos);
    // no_validate gave the driver a set layout Vulkan forbids (binding 0 twice): the traces after it then crashed     //~
    // at random in that process (3 runs of 6), so that version's run ends here, its one WRONG line checked.           //~
    if (std::strcmp(::trace::Variant(), "no_validate") == 0) { std::printf("variant no_validate: %d checks held, %d failed\n", ::trace::Passes(), ::trace::Failures()); std::fflush(stdout); std::_Exit(::trace::Failures() == 0 && ::trace::Passes() > 0 ? 0 : 1); }   //~
}
TRACE(byhand_step14)
{
    const std::unique_ptr<Gpu> own = MakeGpu();   // a device of its own: a wrong version gives the driver a set layout Vulkan forbids
    const Device& device = own->device;
    auto unnamed = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    CHECK(unnamed.HasValue() && unnamed->Handle() != VK_NULL_HANDLE);
    auto two = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).SetBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT).Build(device);
    CHECK(!two.HasValue() && two.GetError().Code() == ErrorCode::InvalidArgument &&
          two.GetError().Detail() == "the descriptor set layout is not valid:\n  binding 0 is declared twice (VUID-VkDescriptorSetLayoutCreateInfo-binding-00279)"
                                     "\n  binding 0 is update-after-bind but the layout lacks UPDATE_AFTER_BIND_POOL (VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)");
}

// =====================================================================================================================
// Step 15
TRACE(step15)
{
    ReflectedBinding camera;
    CHECK(camera.set == 0u && camera.binding == 0u && camera.count == 1u);
    camera.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;     // camera: set 0, binding 0, count 1, a uniform buffer
    ReflectionResult vertex;
    vertex.stage = ShaderStage::Vertex;
    vertex.bindings.push_back(camera);                   // vertex: the vertex shader, declaring camera
    ReflectionResult fragment = vertex;
    fragment.stage = ShaderStage::Fragment;              // fragment: the fragment shader, declaring camera too
    CHECK(fragment.bindings.size() == 1u && fragment.bindings[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
    DescriptorSetLayoutBuilder b;
    b.AddFromReflection(vertex, 0u).AddFromReflection(fragment, 0u);
                                                         // b.Desc().bindings: one, binding 0, UNIFORM_BUFFER, count 1,
                                                         //   stages VERTEX | FRAGMENT
    CHECK(b.Desc().bindings.size() == 1u && b.Desc().bindings[0].binding == 0u && b.Desc().bindings[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER &&
          b.Desc().bindings[0].count == 1u && b.Desc().bindings[0].stages == (VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT));
    WRONG("add_always", b.Desc().bindings.size() == 2u && b.Desc().bindings[0].binding == 0u && b.Desc().bindings[1].binding == 0u);
    WRONG("stage_compute", b.Desc().bindings.size() == 1u && b.Desc().bindings[0].stages == VK_SHADER_STAGE_COMPUTE_BIT);
}
TRACE(byhand_step15)
{
    ReflectedBinding camera; camera.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    ReflectionResult vertex; vertex.stage = ShaderStage::Vertex; vertex.bindings.push_back(camera);
    ReflectionResult fragment = vertex; fragment.stage = ShaderStage::Fragment;
    ReflectedBinding albedo; albedo.binding = 1u; albedo.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; albedo.count = 3u;
    ReflectionResult fragment2 = fragment; fragment2.bindings.push_back(albedo);
    const auto d = DescriptorSetLayoutBuilder().AddFromReflection(vertex, 0u).AddFromReflection(fragment2, 0u).Desc();
    CHECK(d.bindings.size() == 2u && d.bindings[0].stages == (VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT) &&
          d.bindings[1].binding == 1u && d.bindings[1].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER && d.bindings[1].count == 3u &&
          d.bindings[1].stages == VK_SHADER_STAGE_FRAGMENT_BIT);
    const auto set1 = DescriptorSetLayoutBuilder().AddFromReflection(vertex, 1u).Desc();
    CHECK(set1.bindings.empty());
    WRONG("set_ignored", set1.bindings.size() == 1u && set1.bindings[0].binding == 0u);
    ReflectionResult storage = fragment; storage.bindings[0].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    const auto first = DescriptorSetLayoutBuilder().AddFromReflection(vertex, 0u).AddFromReflection(storage, 0u).Desc();
    CHECK(first.bindings.size() == 1u && first.bindings[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER &&
          first.bindings[0].stages == (VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT));
    ReflectionResult runtime = vertex; runtime.bindings[0].count = 0u;
    const auto zero = DescriptorSetLayoutBuilder().AddFromReflection(runtime, 0u).Desc();
    CHECK(zero.bindings.size() == 1u && zero.bindings[0].count == 0u);
    // the add-always version: two bindings numbered 0, which Step 13's rule refuses
    const auto dup = DescriptorSetLayoutBuilder().AddFromReflection(vertex, 0u).AddFromReflection(fragment, 0u).Validate();
    WRONG("add_always", Has(dup, "binding 0 is declared twice"));
}

// =====================================================================================================================
// Step 16
TRACE(step16)
{
    const Device& device = TheGpu().device;                                                   //~
    Result<DescriptorSetLayout> fill = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);   //~
    if (!fill) { CHECK(fill.HasValue()); return; }                                            //~
    const VkDescriptorSetLayout raw = reinterpret_cast<VkDescriptorSetLayout>(uintptr_t{0x42});   //~
    GraphicsPipelineBuilder p;
    p.AddDescriptorSetLayout(*fill);       // p.Desc().setLayouts: fill->Handle(), set 0
    CHECK(p.Desc().setLayouts == std::vector<VkDescriptorSetLayout>{fill->Handle()});
    WRONG("null_handle", p.Desc().setLayouts == std::vector<VkDescriptorSetLayout>{VK_NULL_HANDLE});
    p.AddDescriptorSetLayout(raw);         // p.Desc().setLayouts: fill->Handle(), then raw, set 1
    CHECK(p.Desc().setLayouts == (std::vector<VkDescriptorSetLayout>{fill->Handle(), raw}));
    WRONG("put_first", p.Desc().setLayouts == (std::vector<VkDescriptorSetLayout>{raw, fill->Handle()}));
    WRONG("null_handle", p.Desc().setLayouts == (std::vector<VkDescriptorSetLayout>{VK_NULL_HANDLE, raw}));
}

// =====================================================================================================================
// Step 17
TRACE(step17)
{
    DescriptorAllocatorBuilder a;          // a.Desc(): 256 sets a pool; a set may take 2 UNIFORM_BUFFER,
                                           //   2 STORAGE_BUFFER, 4 COMBINED_IMAGE_SAMPLER, 1 STORAGE_IMAGE
    CHECK(a.Desc().setsPerPool == 256u && a.Desc().perSet.size() == 4u && Count(a.Desc().perSet, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER) == 2u &&
          Count(a.Desc().perSet, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER) == 2u && Count(a.Desc().perSet, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER) == 4u &&
          Count(a.Desc().perSet, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) == 1u);
    std::vector<VkDescriptorPoolSize> sizes = MakeDescriptorPoolSizes(a.Desc());
                                           // sizes: UNIFORM_BUFFER 512, STORAGE_BUFFER 512,
                                           //   COMBINED_IMAGE_SAMPLER 1024, STORAGE_IMAGE 256
    CHECK(sizes.size() == 4u && sizes[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER && sizes[0].descriptorCount == 512u &&
          sizes[1].type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER && sizes[1].descriptorCount == 512u &&
          sizes[2].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER && sizes[2].descriptorCount == 1024u &&
          sizes[3].type == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE && sizes[3].descriptorCount == 256u);
    a.SetSetsPerPool(10u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3u);
                                           // 10 sets a pool; a set may take 3 STORAGE_IMAGE: the defaults are gone
    CHECK(a.Desc().setsPerPool == 10u && a.Desc().perSet.size() == 1u && Count(a.Desc().perSet, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) == 3u);
    WRONG("defaults_kept", a.Desc().setsPerPool == 10u && a.Desc().perSet.size() == 4u && Count(a.Desc().perSet, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) == 3u);
    a.SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2u);
                                           // a set may take 2 STORAGE_IMAGE: set again, not added
    CHECK(a.Desc().perSet.size() == 1u && Count(a.Desc().perSet, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE) == 2u);
    sizes = MakeDescriptorPoolSizes(a.Desc());
                                           // sizes: STORAGE_IMAGE 20
    CHECK(sizes.size() == 1u && sizes[0].type == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE && sizes[0].descriptorCount == 20u);
    WRONG("no_multiply", sizes.size() == 1u && sizes[0].descriptorCount == 2u);
    WRONG("add_twice", sizes.size() == 1u && sizes[0].descriptorCount == 50u);
}
TRACE(byhand_step17)
{
    DescriptorAllocatorBuilder a;
    a.SetSetsPerPool(10u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2u);
    a.SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u);
    auto sizes = MakeDescriptorPoolSizes(a.Desc());
    CHECK(sizes.size() == 2u && sizes[0].type == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE && sizes[0].descriptorCount == 20u &&
          sizes[1].type == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR && sizes[1].descriptorCount == 10u);
    WRONG("clear_every", sizes.size() == 1u && sizes[0].type == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR && sizes[0].descriptorCount == 10u);
    a.SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_SAMPLER, 0u);
    sizes = MakeDescriptorPoolSizes(a.Desc());
    CHECK(sizes.size() == 2u && sizes[0].type != VK_DESCRIPTOR_TYPE_SAMPLER && sizes[1].type != VK_DESCRIPTOR_TYPE_SAMPLER);
    a.AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT);
    CHECK(a.Desc().flags == VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT);
    WRONG("pool_flags_dropped", a.Desc().flags == 0u);
    a.AddFlags(VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT);
    CHECK(a.Desc().flags == (VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT | VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT));
    WRONG("pool_addflags_replace", a.Desc().flags == VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT);
    VkDescriptorPoolInlineUniformBlockCreateInfo extra{};
    CHECK(DescriptorAllocatorBuilder().AddExtensionStruct(&extra).Desc().extensionStructs == std::vector<void*>{&extra});
    WRONG("pool_ext_dropped", DescriptorAllocatorBuilder().AddExtensionStruct(&extra).Desc().extensionStructs.empty());
    {
        Asserts asserts;
        const auto zero = DescriptorAllocatorBuilder().SetSetsPerPool(0u);
        CHECK(asserts.messages.size() == 1u && asserts.messages[0] == "a descriptor pool of 0 sets" && zero.Desc().setsPerPool == 256u);
        WRONG("store_zero", asserts.messages.size() == 1u && zero.Desc().setsPerPool == 0u);
    }
    DescriptorPoolDesc byHand;
    byHand.setsPerPool = 10u;
    byHand.perSet = {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u}};
    const auto merged = MakeDescriptorPoolSizes(byHand);
    CHECK(merged.size() == 1u && merged[0].type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER && merged[0].descriptorCount == 30u);
}

// =====================================================================================================================
// Step 18
TRACE(step18)
{
    const Device& device = TheGpu().device;                                                   //~
    const uint64_t before = ValidationErrorsOnThisThread();                                   //~
    Result<DescriptorSetLayout> one = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
                                                          // one: a set layout of one storage buffer
    if (!one) { CHECK(one.HasValue()); return; }                                              //~
    CHECK(one.HasValue() && one->Bindings().size() == 1u);
    Result<DescriptorAllocator> sets = DescriptorAllocatorBuilder()
        .SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);
                                                          // sets: pools of 2 sets and 2 storage buffers; no pool yet
    CHECK(sets.HasValue() && sets->PoolCount() == 0u);
    WRONG("eager_pool", sets.HasValue() && sets->PoolCount() == 1u);
    Result<VkDescriptorSet> a = sets->Allocate(*one);    // a: a set; 1 pool, which by its count has handed out 1 set, 1 buffer
    CHECK(a.HasValue() && *a != VK_NULL_HANDLE && sets->PoolCount() == 1u);
    Result<VkDescriptorSet> b = sets->Allocate(*one);    // b: another; by its count pool 1 has handed out 2 sets, 2 buffers: full
    CHECK(b.HasValue() && *b != *a && sets->PoolCount() == 1u);
    Result<VkDescriptorSet> c = sets->Allocate(*one);    // c: another, from a second pool; 2 pools
    CHECK(c.HasValue() && *c != *a && *c != *b && sets->PoolCount() == 2u);
    WRONG("never_count", c.HasValue() && sets->PoolCount() == 1u);
    CHECK(ValidationErrorsOnThisThread() == before);
}
TRACE(byhand_step18)
{
    const Device& device = TheGpu().device;
    const uint64_t before = ValidationErrorsOnThisThread();
    auto one = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    auto two = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                   .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    if (!one || !two) { CHECK(false); return; }
    // 7 one-buffer sets from pools of 2: 7 different sets, 4 pools
    auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);
    std::set<VkDescriptorSet> made;
    for (int i = 0; i < 7; ++i) { auto s = sets->Allocate(*one); if (s) made.insert(*s); }
    CHECK(made.size() == 7u && sets->PoolCount() == 4u);
    WRONG("never_count", made.size() == 7u && sets->PoolCount() == 1u);
    // 6 two-buffer sets from pools of 10 sets and 10 buffers: 2 pools
    auto ten = DescriptorAllocatorBuilder().SetSetsPerPool(10u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);
    int ok6 = 0;
    for (int i = 0; i < 6; ++i) ok6 += ten->Allocate(*two).HasValue() ? 1 : 0;
    CHECK(ok6 == 6 && ten->PoolCount() == 2u);
    WRONG("only_sets", ok6 == 6 && ten->PoolCount() == 1u);
    // the set no pool could hold
    auto small = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);
    auto refused = small->Allocate(*two);
    CHECK(!refused.HasValue() && refused.GetError().Code() == ErrorCode::OutOfMemory && small->PoolCount() == 0u &&
          refused.GetError().Detail().find("one set of this layout needs 2 storage buffer descriptors, and a pool holds 1: raise it with DescriptorAllocatorBuilder::SetDescriptorsPerSet") != std::string::npos);
    WRONG("no_impossible", refused.HasValue() && small->PoolCount() == 1u);
    auto again = small->Allocate(*two);
    WRONG("no_impossible", again.HasValue() && small->PoolCount() == 2u);
    // a type named by its number
    auto texel = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    auto defaults = DescriptorAllocator::Create(device);
    CHECK(defaults.HasValue() && defaults->PoolCount() == 0u && texel.HasValue());
    WRONG("eager_pool", defaults.HasValue() && defaults->PoolCount() == 1u);
    if (!texel) { CHECK(false); return; }
    auto t = defaults->Allocate(*texel);
    CHECK(!t.HasValue() && t.GetError().Code() == ErrorCode::OutOfMemory && int(VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER) == 4 &&
          t.GetError().Detail().find("one set of this layout needs 1 descriptor type 4 descriptors, and a pool holds 0: ") != std::string::npos);
    // Create with 0 sets per pool
    DescriptorPoolDesc none;
    none.setsPerPool = 0u;
    auto refusedCreate = DescriptorAllocator::Create(device, none);
    CHECK(!refusedCreate.HasValue() && refusedCreate.GetError().Code() == ErrorCode::InvalidArgument &&
          refusedCreate.GetError().Detail().find("a descriptor pool of 0 sets: setsPerPool must be above 0") != std::string::npos);
    WRONG("zero_sets_taken", refusedCreate.HasValue());
    // maxSets one larger: nothing a run here can see
    auto plus = DescriptorAllocatorBuilder().SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);
    for (int i = 0; i < 3; ++i) (void)plus->Allocate(*one);
    WRONG("maxsets_plus", plus->PoolCount() == 2u);
    CHECK(ValidationErrorsOnThisThread() == before);
}

// =====================================================================================================================
// Step 19
TRACE(step19)
{
    const Device& device = TheGpu().device;                                                   //~
    Result<DescriptorSetLayout> one = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);   //~
    if (!one) { CHECK(one.HasValue()); return; }                                              //~
    Result<DescriptorAllocator> sets = DescriptorAllocatorBuilder().SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);   //~
    for (int i = 0; i < 3; ++i) (void)sets->Allocate(*one);                                   //~
    CHECK(sets->PoolCount() == 2u);
    sets->ResetPools();                                   // every set given back; still 2 pools, each with nothing handed out
    CHECK(sets->PoolCount() == 2u);
    WRONG("destroyed", sets->PoolCount() == 0u);
    Result<VkDescriptorSet> d = sets->Allocate(*one);    // d: a set from the first pool; still 2 pools
    CHECK(d.HasValue() && sets->PoolCount() == 2u);
    // d from the first pool: d and the next set fill it, and the one after goes in the second pool: still 2 pools.  //~
    // From the second pool instead (the current pool not reset), the third set after the reset opens a third pool. //~
    (void)sets->Allocate(*one);                                                               //~
    (void)sets->Allocate(*one);                                                               //~
    CHECK(sets->PoolCount() == 2u);
    WRONG("current_kept", sets->PoolCount() == 3u);
}
TRACE(byhand_step19)
{
    const Device& device = TheGpu().device;
    const uint64_t before = ValidationErrorsOnThisThread();
    auto one = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    if (!one) { CHECK(one.HasValue()); return; }   // a wrong version may refuse every set layout
    auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(2u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(device);
    int okAll = 0;
    for (int round = 0; round < 3; ++round)
    {
        for (int i = 0; i < 5; ++i) okAll += sets->Allocate(*one).HasValue() ? 1 : 0;
        sets->ResetPools();
    }
    const size_t pools = sets->PoolCount();
    std::printf("  [%s] three rounds of 5 sets from pools of 2, reset between: %zu pools\n", ::trace::Variant(), pools);
    CHECK(okAll == 15 && pools == 3u);
    WRONG("counts_kept", okAll == 15 && pools == 8u);
    WRONG("current_kept", okAll == 15 && pools == 7u);
    WRONG("first_only", okAll == 15 && pools == 3u);
    WRONG("destroyed", okAll == 15 && pools == 0u);
    auto more = sets->Allocate(*one);
    CHECK(more.HasValue() && sets->PoolCount() == 3u);
    WRONG("first_only", more.HasValue() && ValidationErrorsOnThisThread() == before);
    CHECK(ValidationErrorsOnThisThread() == before);
}
