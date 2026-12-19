// Lesson 42's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 42 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src), which is linked first, so the answer's definitions are what runs. The
// byhand_ traces check the further cases and the By-hand answers.
// The GPU traces (Steps 9 to 11) run on this machine's lavapipe (llvmpipe, LLVM 21.1.7) with validation layer 1.4.357,
// through the framework's own Instance (validation on, FRG's messenger) and a second messenger that answers VK_TRUE
// to each error, as the tests' StopReportedCalls does: a call the layer reports stops in the layer, "in the tests".
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Descriptors/BindlessTable.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <Shaders/ShaderModule.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>


using namespace FRG::Core;
using namespace FRG::Commands;
using namespace FRG::Descriptors;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;

// Unbuffered: a wrong version run with every CHECK on (the bite run) still shows what it failed if it then crashes.
static const int kUnbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

static bool Runs(const std::vector<WriteRun>& runs, std::initializer_list<std::pair<uint32_t, uint32_t>> want)
{
    if (runs.size() != want.size()) return false;
    size_t i = 0;
    for (const auto& [first, count] : want)
    {
        if (runs[i].firstIndex != first || runs[i].count != count) return false;
        ++i;
    }
    return true;
}
static std::vector<BindlessUpdate> At(std::initializer_list<uint32_t> indices)
{
    std::vector<BindlessUpdate> u;
    for (uint32_t i : indices) u.push_back(BindlessUpdate{i});
    return u;
}
static const char* const kAllSix = "runtimeDescriptorArray, descriptorBindingPartiallyBound, "
                                   "descriptorBindingSampledImageUpdateAfterBind, descriptorBindingUpdateUnusedWhilePending, "
                                   "descriptorBindingVariableDescriptorCount, shaderSampledImageArrayNonUniformIndexing";

// =====================================================================================================================
// Step 8
TRACE(step8)
{
    VkDescriptorBindingFlags flags = RequiredBindingFlags();
                                         // flags: PARTIALLY_BOUND | UPDATE_AFTER_BIND | UPDATE_UNUSED_WHILE_PENDING
                                         //        | VARIABLE_DESCRIPTOR_COUNT
    CHECK(flags == (VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
                    VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT | VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT));
    WRONG("flag_missing", flags == (VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
                                    VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT));
    std::vector<BindlessUpdate> updates{BindlessUpdate{7u}, BindlessUpdate{2u}, BindlessUpdate{3u},
                                        BindlessUpdate{8u}, BindlessUpdate{3u}, BindlessUpdate{12u}};
                                         // updates: slots 7, 2, 3, 8, 3, 12, in the order a frame named them
    std::vector<WriteRun> runs = GroupWrites(updates);
                                         // runs: {2, 2}, {7, 2}, {12, 1}: slots 2 and 3, 7 and 8, then 12
                                         // updates: as it was, 7, 2, 3, 8, 3, 12
    CHECK(Runs(runs, {{2u, 2u}, {7u, 2u}, {12u, 1u}}));
    CHECK(updates.size() == 6u && updates[0].index == 7u && updates[1].index == 2u && updates[2].index == 3u &&
          updates[3].index == 8u && updates[4].index == 3u && updates[5].index == 12u);
    WRONG("unsorted", Runs(runs, {{7u, 1u}, {2u, 2u}, {8u, 1u}, {3u, 1u}, {12u, 1u}}));
    WRONG("dup_as_gap", Runs(runs, {{2u, 2u}, {3u, 1u}, {7u, 2u}, {12u, 1u}}));
    WRONG("last_lost", Runs(runs, {{2u, 2u}, {7u, 2u}}));
    WRONG("gap_spanned", Runs(runs, {{2u, 11u}}));
}
TRACE(byhand_step8)
{
    // The further cases: the tests' inputs
    CHECK(Runs(GroupWrites(At({4u, 5u, 6u})), {{4u, 3u}}));
    CHECK(Runs(GroupWrites(At({0u, 1u, 5u, 6u})), {{0u, 2u}, {5u, 2u}}));
    CHECK(Runs(GroupWrites(At({7u, 2u, 8u, 1u})), {{1u, 2u}, {7u, 2u}}));
    CHECK(Runs(GroupWrites(At({3u, 3u, 4u})), {{3u, 2u}}));
    CHECK(GroupWrites({}).empty());
    CHECK(Runs(GroupWrites(At({42u})), {{42u, 1u}}));
    // By hand
    const std::vector<WriteRun> unsorted = GroupWrites(At({7u, 2u, 8u, 1u}));
    WRONG("unsorted", Runs(unsorted, {{7u, 1u}, {2u, 1u}, {8u, 1u}, {1u, 1u}}));
    const std::vector<WriteRun> twice = GroupWrites(At({3u, 3u, 4u}));
    WRONG("dup_as_gap", Runs(twice, {{3u, 1u}, {3u, 2u}}));
    const std::vector<WriteRun> one = GroupWrites(At({42u}));
    WRONG("last_lost", one.empty());
    const std::vector<WriteRun> gap = GroupWrites(At({0u, 1u, 5u, 6u}));
    WRONG("gap_spanned", Runs(gap, {{0u, 7u}}));
    const std::vector<WriteRun> none = GroupWrites({});
    WRONG("empty_one_zero", Runs(none, {{0u, 0u}}));
}

// =====================================================================================================================
// The GPU: an instance with the validation layer on, and a messenger that stops each call the layer reports (as the
// tests' does), recording each error's VUID and, after " | ", the layer's message (which names the call).
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Stop(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    const std::string id = data->pMessageIdName ? data->pMessageIdName : "";
    g_reports.push_back(id + " | " + (data->pMessage ? data->pMessage : ""));
    if (*::trace::Variant()) std::printf("  report: %s\n", id.c_str());
    return VK_TRUE;
}
static size_t Reported(const char* id)
{
    return static_cast<size_t>(std::count_if(g_reports.begin(), g_reports.end(), [&](const std::string& r) {
        return r.substr(0, r.find(" | ")).find(id) != std::string::npos;
    }));
}
// Reports whose VUID holds `id` and whose message names the call `call` ("vkCreateDescriptorSetLayout()").
static size_t ReportedAt(const char* id, const char* call)
{
    return static_cast<size_t>(std::count_if(g_reports.begin(), g_reports.end(), [&](const std::string& r) {
        const size_t bar = r.find(" | ");
        return r.substr(0, bar).find(id) != std::string::npos && r.find(call, bar) != std::string::npos;
    }));
}
struct Base
{
    Instance                 instance;
    VkDebugUtilsMessengerEXT stop{VK_NULL_HANDLE};
    ~Base()
    {
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (stop && destroy) destroy(instance.Handle(), stop, nullptr);
    }
};
static Base& TheBase()
{
    static std::unique_ptr<Base> base = [] {
        auto instance = InstanceBuilder().SetApplicationName("lesson 42 traces").SetValidation(true).Build();
        if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
        std::unique_ptr<Base> b(new Base{std::move(instance).Value()});
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = Stop;
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(b->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
        if (create) create(b->instance.Handle(), &mi, nullptr, &b->stop);
        return b;
    }();
    return *base;
}

// Textures to put in a table: 1 x 1 images of one colour each, ready to sample, and a nearest sampler.
struct Textures
{
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    std::optional<Sampler>         sampler;
    std::vector<Image>             images;   // red, green, blue, white
    ~Textures() { images.clear(); sampler.reset(); pool.reset(); allocator.reset(); }
};
static std::unique_ptr<Textures> MakeTextures(const Device& device)
{
    auto t = std::make_unique<Textures>();
    t->allocator.emplace(AllocatorBuilder().Build(device).Value());
    CommandPoolDesc desc;
    desc.queueFamily = device.GraphicsQueue().FamilyIndex();
    t->pool.emplace(CommandPool::Create(device, desc).Value());
    t->sampler.emplace(SamplerBuilder().SetFilter(Filter::Nearest).Build(device).Value());
    const float colours[4][3] = {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}, {1.f, 1.f, 1.f}};
    for (const auto& c : colours)
    {
        Image image = ImageBuilder().SetExtent(1u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, *t->allocator).Value();
        (void)ImmediateSubmit(device, *t->pool, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            const VkClearColorValue value{{c[0], c[1], c[2], 1.f}};
            const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &value, 1u, &all);
            TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        t->images.push_back(std::move(image));
    }
    return t;
}
// One combined image sampler written into element `element` of binding 0 of `set`, by hand, as the tests write it;
// returns how many errors the layer reported for the write (each one stopped the write).
static size_t WriteOne(const Device& device, VkDescriptorSet set, uint32_t element, const Textures& t)
{
    const size_t before = g_reports.size();
    const VkDescriptorImageInfo ii{t.sampler->Handle(), t.images[3].View(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = set; w.dstBinding = 0u; w.dstArrayElement = element; w.descriptorCount = 1u;
    w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii;
    vkUpdateDescriptorSets(device.Handle(), 1u, &w, 0u, nullptr);
    return g_reports.size() - before;
}

// A device made as Step 9 makes it, kept for Steps 10 and 11.
struct Gpu
{
    Device                    device;
    std::unique_ptr<Textures> textures;
    ~Gpu() { textures.reset(); }
};
static Gpu& TheGpu()
{
    static std::unique_ptr<Gpu> gpu = [] {
        DeviceBuilder builder;
        builder.SetPresentRequired(false);
        builder.SetDescriptorIndexing(true);
        auto device = builder.Build(TheBase().instance);
        if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
        std::unique_ptr<Gpu> g(new Gpu{std::move(device).Value(), nullptr});
        g->textures = MakeTextures(g->device);
        return g;
    }();
    return *gpu;
}
static bool AllSixOn(const VkPhysicalDeviceVulkan12Features& f)
{
    return f.runtimeDescriptorArray && f.descriptorBindingPartiallyBound && f.descriptorBindingSampledImageUpdateAfterBind &&
           f.descriptorBindingUpdateUnusedWhilePending && f.descriptorBindingVariableDescriptorCount &&
           f.shaderSampledImageArrayNonUniformIndexing;
}

// =====================================================================================================================
// Step 9
TRACE(step9)
{
    const Instance& instance = TheBase().instance;                                                                     //~
    g_reports.clear();                                                                                                 //~
    DeviceBuilder builder;
    builder.SetPresentRequired(false);                  // builder: no window, so no queue family need present
    builder.SetDescriptorIndexing(true);                // builder.Desc().features.descriptorIndexing: true
    CHECK(builder.Desc().features.descriptorIndexing);
    WRONG("setter_not_stored", !builder.Desc().features.descriptorIndexing);
    Result<Device> device = builder.Build(instance);    // device->EnabledVulkan12Features(): the six descriptor
                                                        //   indexing features on, and descriptorIndexing
    if (!device) { CHECK(device.HasValue()); return; }                                                                 //~
    CHECK(AllSixOn(device->EnabledVulkan12Features()) && device->EnabledVulkan12Features().descriptorIndexing);
    WRONG("setter_not_stored", !device->EnabledVulkan12Features().runtimeDescriptorArray &&
                               !device->EnabledVulkan12Features().descriptorIndexing);
    Result<DescriptorSetLayout> layout = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u)
        .SetBindingFlags(RequiredBindingFlags())
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).Build(*device);
                                                        // layout: binding 0, at most 8 combined image samplers
    CHECK(layout.HasValue() && layout->Bindings().size() == 1u && layout->Bindings()[0].count == 8u);
    WRONG("setter_not_stored", !layout.HasValue() &&
                               ReportedAt("VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo", "vkCreateDescriptorSetLayout()") >= 1u &&
                               ReportedAt("VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo", "vkCreateDescriptorSetLayout()") ==
                                   Reported("VUID-VkDescriptorSetLayoutBindingFlagsCreateInfo"));
    if (!layout) return;                                                                                               //~
    Result<DescriptorAllocator> sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u)
        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8u)
        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT).Build(*device);
                                                        // sets: pools of 1 set and 8 combined image samplers
    Result<VkDescriptorSet> set = sets->Allocate(*layout, 3u);
                                                        // set: binding 0 has 3 elements, 0 to 2
    if (!set) { CHECK(set.HasValue()); return; }                                                                       //~
    const auto textures = MakeTextures(*device);                                                                      //~
    const size_t at2 = WriteOne(*device, *set, 2u, *textures);                                                        //~
    const size_t at3 = WriteOne(*device, *set, 3u, *textures);                                                        //~
    CHECK(at2 == 0u && at3 == 1u && Reported("VUID-VkWriteDescriptorSet-dstArrayElement-00321") == 1u && g_reports.size() == 1u);
    WRONG("no_count", at2 == 1u && Reported("VUID-VkWriteDescriptorSet-dstBinding-00316") >= 1u);
    WRONG("set_count_zero", at2 == 1u && Reported("VUID-VkWriteDescriptorSet-dstBinding-00316") >= 1u);
}
// The contract: Allocate with a count of 0 is Lesson 30's Allocate. From a layout with a variable-sized binding, both
// give a set whose binding has 0 elements (a write of element 0 is reported, 00316); from a layout without one, both
// give a set whose element 0 takes a write with no message.
TRACE(byhand_step9)
{
    const Device& device = TheGpu().device;
    const Textures& t = *TheGpu().textures;
    g_reports.clear();
    Result<DescriptorSetLayout> variable = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u)
        .SetBindingFlags(RequiredBindingFlags())
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).Build(device);
    Result<DescriptorSetLayout> fixed = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT).Build(device);
    Result<DescriptorAllocator> sets = DescriptorAllocatorBuilder().SetSetsPerPool(4u)
        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8u)
        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT).Build(device);
    if (!variable || !fixed || !sets) { CHECK(variable.HasValue() && fixed.HasValue() && sets.HasValue()); return; }
    const Result<VkDescriptorSet> zero = sets->Allocate(*variable, 0u);
    const Result<VkDescriptorSet> old = sets->Allocate(*variable);
    const Result<VkDescriptorSet> zeroFixed = sets->Allocate(*fixed, 0u);
    const Result<VkDescriptorSet> oldFixed = sets->Allocate(*fixed);
    if (!zero || !old || !zeroFixed || !oldFixed)
    {
        CHECK(zero.HasValue() && old.HasValue() && zeroFixed.HasValue() && oldFixed.HasValue());
        return;
    }
    const size_t atZero = WriteOne(device, *zero, 0u, t);
    const size_t atOld = WriteOne(device, *old, 0u, t);
    const size_t atZeroFixed = WriteOne(device, *zeroFixed, 0u, t);
    const size_t atOldFixed = WriteOne(device, *oldFixed, 0u, t);
    CHECK(atZero == 1u && atOld == 1u && Reported("VUID-VkWriteDescriptorSet-dstBinding-00316") == 2u);
    CHECK(atZeroFixed == 0u && atOldFixed == 0u && g_reports.size() == 2u);
}

// =====================================================================================================================
// Step 10
TRACE(step10)
{
    const Device& device = TheGpu().device;                                                                            //~
    g_reports.clear();                                                                                                 //~
    VkPhysicalDeviceVulkan12Features none{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
                                                        // none: every feature VK_FALSE
    std::string missing = MissingDescriptorIndexing(none);
        // missing: "runtimeDescriptorArray, descriptorBindingPartiallyBound,
        //   descriptorBindingSampledImageUpdateAfterBind, descriptorBindingUpdateUnusedWhilePending,
        //   descriptorBindingVariableDescriptorCount, shaderSampledImageArrayNonUniformIndexing"
    CHECK(missing == kAllSix);
    WRONG("missing_no_comma", missing.find(", ") == std::string::npos && missing.rfind("runtimeDescriptorArraydescriptorBinding", 0) == 0u);
    missing = MissingDescriptorIndexing(device.EnabledVulkan12Features());   // missing: "", Step 9's device has all six
    CHECK(missing.empty());
    Result<BindlessTable> table = BindlessTable::Create(device, 8u, 2u);
        // table: Capacity() 8, Used() 0, Pending() 0; Handle() its set, Layout() that set's layout
    CHECK(table.HasValue() && table->Capacity() == 8u && table->Used() == 0u && table->Pending() == 0u &&
          table->Handle() != VK_NULL_HANDLE && table->Layout() != VK_NULL_HANDLE && g_reports.empty());
    WRONG("no_layout_flag", !table.HasValue() && table.GetError().Code() == ErrorCode::InvalidArgument &&
                            table.GetError().Detail() == "the descriptor set layout is not valid:\n  binding 0 is update-after-bind "
                                                         "but the layout lacks UPDATE_AFTER_BIND_POOL (VUID-VkDescriptorSetLayoutCreateInfo-flags-03000)");
    WRONG("no_pool_flag", !table.HasValue() && table.GetError().Code() == ErrorCode::VulkanCallFailed &&
                          table.GetError().Detail().find("vkAllocateDescriptorSets") != std::string::npos &&
                          Reported("VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044") == 1u);
}
TRACE(byhand_step10)
{
    const Device& device = TheGpu().device;
    g_reports.clear();
    // The further cases
    const Result<BindlessTable> empty = BindlessTable::Create(device, 0u, 2u);
    CHECK(!empty.HasValue() && empty.GetError().Code() == ErrorCode::InvalidArgument &&
          empty.GetError().Detail() == "a bindless table of capacity 0");
    {
        DeviceBuilder plainBuilder;
        plainBuilder.SetPresentRequired(false);
        Result<Device> plain = plainBuilder.Build(TheBase().instance);
        CHECK(plain.HasValue());
        if (plain)
        {
            const Result<BindlessTable> refused = BindlessTable::Create(*plain, 8u, 2u);
            CHECK(!refused.HasValue() && refused.GetError().Code() == ErrorCode::FeatureUnsupported &&
                  refused.GetError().Detail() == std::string("a bindless table needs descriptor indexing; the device was made without ") +
                                                     kAllSix + ": DeviceFeatureSet::DescriptorIndexing(), or DeviceBuilder::SetDescriptorIndexing(true)");
            WRONG("judged_by_flag", !refused.HasValue() && refused.GetError().Code() == ErrorCode::FeatureUnsupported);
        }
    }
    {
        const VkPhysicalDevice gpu = TheBase().instance.EnumeratePhysicalDevices().at(0);
        DeviceFeatureSet wanted;
        wanted.DescriptorIndexing();
        DeviceBuilder appBuilder;
        appBuilder.SetPresentRequired(false);
        const bool applied = wanted.ApplyTo(appBuilder, gpu).HasValue();
        Result<Device> app = appBuilder.Build(TheBase().instance);
        CHECK(applied && app.HasValue());
        if (app)
        {
            const Result<BindlessTable> made = BindlessTable::Create(*app, 8u, 2u);
            CHECK(!app->EnabledFeatures().descriptorIndexing && made.HasValue());
            WRONG("judged_by_flag", !made.HasValue() && made.GetError().Code() == ErrorCode::FeatureUnsupported);
        }
    }
    VkPhysicalDeviceVulkan12Features f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    f.descriptorIndexing = VK_TRUE;
    CHECK(MissingDescriptorIndexing(f) == kAllSix);
    f.runtimeDescriptorArray = f.descriptorBindingPartiallyBound = f.descriptorBindingSampledImageUpdateAfterBind =
        f.descriptorBindingUpdateUnusedWhilePending = f.descriptorBindingVariableDescriptorCount = VK_TRUE;
    CHECK(MissingDescriptorIndexing(f) == "shaderSampledImageArrayNonUniformIndexing");
    WRONG("missing_last_left_out", MissingDescriptorIndexing(f).empty());
    f.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
    CHECK(MissingDescriptorIndexing(f).empty());
    CHECK(g_reports.empty());
}

// =====================================================================================================================
// Step 11: the tests' bindless.comp (frg/tests/RawCompute.hpp), dispatched by hand: it reads elements 0, 1 and 2 of the
// table (set 0) and writes the three colours to a buffer (set 1).
static const char* kBindlessComp =
    "#version 450\n"
    "#extension GL_EXT_nonuniform_qualifier : require\n"
    "layout(local_size_x = 1) in;\n"
    "layout(set = 0, binding = 0) uniform sampler2D textures[];\n"
    "layout(set = 1, binding = 0) buffer Out { vec4 v[]; } outBuf;\n"
    "void main() { for (int i = 0; i < 3; ++i) outBuf.v[i] = texture(textures[i], vec2(0.5)); }\n";
// What the shader read at elements 0, 1 and 2, as "rgb" triples of 0 and 1 ("100 010 001" is red, green, blue).
static std::string ReadThree(const Device& device, const BindlessTable& table, CommandPool& pool, MemoryAllocator& allocator)
{
    const VkDevice d = device.Handle();
    auto outLayout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    auto outSets = DescriptorAllocator::Create(device);
    if (!outLayout || !outSets) return "no output set";
    auto outSet = outSets->Allocate(*outLayout);
    if (!outSet) return "no output set";
    Buffer out = BufferBuilder().SetSize(48u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostCached)
                     .Build(device, allocator).Value();
    std::memset(out.MappedData(), 0, 48u);
    DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(device, *outSet);
    auto code = CompileGlsl(kBindlessComp, ShaderStage::Compute, "bindless.comp");
    if (!code) return "no SPIR-V: " + code.GetError().Detail();
    VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    smi.codeSize = code->spirv.size() * 4u; smi.pCode = code->spirv.data();
    VkShaderModule module = VK_NULL_HANDLE;
    vkCreateShaderModule(d, &smi, nullptr, &module);
    const VkDescriptorSetLayout layouts[2] = {table.Layout(), outLayout->Handle()};
    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    li.setLayoutCount = 2u; li.pSetLayouts = layouts;
    VkPipelineLayout pl = VK_NULL_HANDLE;
    vkCreatePipelineLayout(d, &li, nullptr, &pl);
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.layout = pl;
    ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    ci.stage.module = module; ci.stage.pName = "main";
    VkPipeline pipeline = VK_NULL_HANDLE;
    vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
    vkDestroyShaderModule(d, module, nullptr);
    const VkDescriptorSet sets[2] = {table.Handle(), *outSet};
    (void)ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0u, 2u, sets, 0u, nullptr);
        vkCmdDispatch(cb, 1u, 1u, 1u);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
    });
    vkDestroyPipeline(d, pipeline, nullptr);
    vkDestroyPipelineLayout(d, pl, nullptr);
    float v[12];
    std::memcpy(v, out.MappedData(), sizeof v);
    std::string seen;
    for (int k = 0; k < 3; ++k)
    {
        if (k) seen += ' ';
        for (int c = 0; c < 3; ++c) seen += std::fabs(v[4 * k + c] - 1.f) < 0.01f ? '1' : std::fabs(v[4 * k + c]) < 0.01f ? '0' : '?';
    }
    return seen;
}
static bool Full(const Result<uint32_t>& r, uint32_t inUse, uint32_t waiting)
{
    return !r.HasValue() && r.GetError().Code() == ErrorCode::OutOfMemory &&
           r.GetError().Detail() == "the bindless table is full: 3 slots, " + std::to_string(inUse) + " in use and " +
                                        std::to_string(waiting) + " removed and waiting for the frames in flight";
}

TRACE(step11)
{
    const Device& device = TheGpu().device;                                                                            //~
    Textures& t = *TheGpu().textures;                                                                                  //~
    const Image& red = t.images[0];                                                                                    //~
    const Image& green = t.images[1];                                                                                  //~
    const Image& blue = t.images[2];                                                                                   //~
    const VkSampler sampler = t.sampler->Handle();                                                                     //~
    g_reports.clear();                                                                                                 //~
    Result<BindlessTable> table = BindlessTable::Create(device, 3u, 2u);   // 3 slots; a removed one waits 2 frames
    if (!table) { CHECK(table.HasValue()); return; }                                                                   //~
    Result<uint32_t> r = table->Add(red.View(), sampler);       // r: 0, and element 0 holds red;  Used() 1
    CHECK(r.HasValue() && *r == 0u && table->Used() == 1u);
    Result<uint32_t> g = table->Add(green.View(), sampler);     // g: 1;  Used() 2
    CHECK(g.HasValue() && *g == 1u && table->Used() == 2u);
    Result<uint32_t> b = table->Add(blue.View(), sampler);      // b: 2;  Used() 3
                                                                // a shader reads red, green, blue at 0, 1, 2
    CHECK(b.HasValue() && *b == 2u && table->Used() == 3u && table->Pending() == 0u);
    CHECK(ReadThree(device, *table, *t.pool, *t.allocator) == "100 010 001");
    Result<uint32_t> full = table->Add(red.View(), sampler);
        // full: OutOfMemory, "the bindless table is full: 3 slots, 3 in use and 0 removed and waiting for the
        //   frames in flight"
    CHECK(Full(full, 3u, 0u));
    WRONG("full_takes_zero", full.HasValue() && *full == 0u && g_reports.empty() &&
                             ReadThree(device, *table, *t.pool, *t.allocator) == "100 010 001");   // red over red, no word
    bool removed = table->Remove(1u);                           // removed: true;  Used() 2, Pending() 1
    CHECK(removed && table->Used() == 2u && table->Pending() == 1u);
    WRONG("used_counts_pending", removed && table->Used() == 3u && table->Pending() == 1u);
    table->EndFrame();                                          // index 1 has waited one frame of two
    table->EndFrame();                                          // two: index 1 is free again;  Pending() 0
    CHECK(table->Pending() == 0u && table->Used() == 2u);
    Result<uint32_t> again = table->Add(green.View(), sampler);   // again: 1;  Used() 3
    CHECK(again.HasValue() && *again == 1u && table->Used() == 3u && g_reports.empty());
    WRONG("endframe_dropped", Full(again, 2u, 1u) && table->Pending() == 1u);   // refused, OutOfMemory
}
TRACE(byhand_step11)
{
    const Device& device = TheGpu().device;
    Textures& t = *TheGpu().textures;
    const VkSampler sampler = t.sampler->Handle();
    g_reports.clear();
    Result<BindlessTable> table = BindlessTable::Create(device, 3u, 2u);
    if (!table) { CHECK(table.HasValue()); return; }
    for (int i = 0; i < 3; ++i) (void)table->Add(t.images[3].View(), sampler);
    const bool first = table->Remove(1u);
    const bool second = table->Remove(1u);
    CHECK(first && !second);
    WRONG("remove_always_true", first && second);
    const Result<uint32_t> before = table->Add(t.images[3].View(), sampler);   // no EndFrame yet
    CHECK(Full(before, 2u, 1u));
    WRONG("slots_no_wait", before.HasValue() && *before == 1u);
    table->EndFrame();
    const Result<uint32_t> afterOne = table->Add(t.images[3].View(), sampler);
    CHECK(Full(afterOne, 2u, 1u));
    WRONG("endframe_dropped", Full(afterOne, 2u, 1u));
    table->EndFrame();
    const Result<uint32_t> afterTwo = table->Add(t.images[3].View(), sampler);
    CHECK(afterTwo.HasValue() && *afterTwo == 1u);
    WRONG("endframe_dropped", Full(afterTwo, 2u, 1u));
    CHECK(g_reports.empty());
}
