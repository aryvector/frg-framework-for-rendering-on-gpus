/**
 * @file    Test42BindlessTable.cpp
 * @brief   Lesson 42. The descriptor side of a bindless table.
 */
#include "RawCompute.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <cmath>
#include <cstring>
#include "TestSupport.hpp"
#include <Descriptors/BindlessTable.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/Instance.hpp>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;

TEST_SUITE("L42")
{

static BindlessUpdate At(uint32_t index)
{
    BindlessUpdate update;
    update.index = index;
    update.view = reinterpret_cast<VkImageView>(static_cast<uintptr_t>(index + 1u));
    return update;
}

FRG_TEST("Consecutive updates collapse into one write",
         "One VkWriteDescriptorSet covers a run of array elements. A thousand "
         "textures updated individually is a thousand writes; grouped, it is "
         "one write per run of consecutive slots.",
         "Walk the sorted list and extend the current run while each index is "
         "one past the last.")
{
    const auto runs = GroupWrites({At(4u), At(5u), At(6u)});
    REQUIRE(runs.size() == 1u);
    CHECK(runs[0].firstIndex == 4u);
    CHECK(runs[0].count == 3u);
}

FRG_TEST("A gap starts a new write",
         "Descriptor array elements are only consecutive if their indices are. "
         "Spanning a gap would write slots nobody asked to change.",
         "Start a new run wherever the index is not exactly one past the "
         "previous.")
{
    const auto runs = GroupWrites({At(0u), At(1u), At(5u), At(6u)});
    REQUIRE(runs.size() == 2u);
    CHECK(runs[0].count == 2u);
    CHECK(runs[1].firstIndex == 5u);
    CHECK(runs[1].count == 2u);
}

FRG_TEST("Unsorted input is grouped correctly",
         "Updates arrive in whatever order the streaming system finished them, "
         "which is never sorted.",
         "Sort before walking. Grouping an unsorted list breaks a run wherever "
         "neighbouring slots are not neighbours in the list, and can name one "
         "slot in two runs.")
{
    const auto runs = GroupWrites({At(7u), At(2u), At(8u), At(1u)});
    REQUIRE(runs.size() == 2u);
    CHECK(runs[0].firstIndex == 1u);
    CHECK(runs[0].count == 2u);
    CHECK(runs[1].firstIndex == 7u);
    CHECK(runs[1].count == 2u);
}

FRG_TEST("A duplicate index does not lengthen a run",
         "Two updates to the same slot in one frame is ordinary — a texture "
         "replaced twice. A run of length two spanning one index would write "
         "past the slot the caller meant.",
         "After sorting, an index equal to the previous is not one past it. "
         "Keep the run at its current length.")
{
    const auto runs = GroupWrites({At(3u), At(3u), At(4u)});
    REQUIRE(runs.size() == 1u);
    CHECK(runs[0].firstIndex == 3u);
    CHECK(runs[0].count == 2u);
}

FRG_TEST("An empty list produces no writes",
         "A frame where nothing changed is the common case. It must not produce "
         "a write of zero descriptors, which Vulkan rejects.",
         "Return an empty vector rather than one run of count zero.")
{
    CHECK(GroupWrites({}).empty());
}

FRG_TEST("A single update produces one write of one",
         "The degenerate case, and the one a loop written for runs often gets "
         "wrong by never closing the final run.",
         "Make sure the last run is emitted after the loop ends.")
{
    const auto runs = GroupWrites({At(42u)});
    REQUIRE(runs.size() == 1u);
    CHECK(runs[0].firstIndex == 42u);
    CHECK(runs[0].count == 1u);
}

FRG_TEST("The binding flags include all four a bindless table needs",
         "Three of the flags each allow a use the table makes, and the fourth "
         "lets the size be chosen at allocation. Missing PARTIALLY_BOUND makes "
         "unwritten slots illegal; missing UPDATE_AFTER_BIND makes it illegal "
         "to rewrite, after the bind, a descriptor the command buffer uses.",
         "Combine all four rather than the two that make a simple case work.")
{
    const auto flags = RequiredBindingFlags();
    CHECK((flags & VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT) != 0u);
    CHECK((flags & VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT) != 0u);
    CHECK((flags & VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT) != 0u);
    CHECK((flags & VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT) != 0u);
}

// ------------------------------------------------------------------ the table on the GPU, judged by a shader indexing it

namespace {
// A 1 x 1 texture of one colour, ready to sample.
Image SolidTexture(FRG::Test::Kit& kit, float r, float g, float b)
{
    auto t = ImageBuilder().SetExtent(1u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                 .Build(kit.gpu.device, *kit.allocator);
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
std::unique_ptr<FRG::Test::Kit> BindlessKit() { return FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetDescriptorIndexing(true); }); }
} // namespace

FRG_TEST("MissingDescriptorIndexing names each feature of the six that is off",
         "A device without one of them is refused; the message must say which, so the app knows what to ask for.",
         "Six members of VkPhysicalDeviceVulkan12Features, in the header's order; each not VK_TRUE named, joined by \", \".")
{
    VkPhysicalDeviceVulkan12Features f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    CHECK(MissingDescriptorIndexing(f) == "runtimeDescriptorArray, descriptorBindingPartiallyBound, "
                                          "descriptorBindingSampledImageUpdateAfterBind, descriptorBindingUpdateUnusedWhilePending, "
                                          "descriptorBindingVariableDescriptorCount, shaderSampledImageArrayNonUniformIndexing");
    f.descriptorIndexing = VK_TRUE;   // the minimum set: not one of the six, and not asked for
    CHECK(MissingDescriptorIndexing(f).find("runtimeDescriptorArray") == 0u);
    f.runtimeDescriptorArray = f.descriptorBindingPartiallyBound = f.descriptorBindingSampledImageUpdateAfterBind =
        f.descriptorBindingUpdateUnusedWhilePending = f.descriptorBindingVariableDescriptorCount = VK_TRUE;
    CHECK(MissingDescriptorIndexing(f) == "shaderSampledImageArrayNonUniformIndexing");
    f.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
    CHECK(MissingDescriptorIndexing(f).empty());
}

FRG_TEST("A device an app's DeviceFeatureSet made is accepted; one without a feature of the six is refused, naming it",
         "An app makes its device with App::CreateDevice and a DeviceFeatureSet, never with DeviceBuilder's setter. "
         "Create must judge the device by what it was made with, however that was asked for.",
         "Create: MissingDescriptorIndexing of device.EnabledVulkan12Features(); not empty is FeatureUnsupported, "
         "the message naming what is missing. Device::Create keeps the Vulkan 1.2 features it enabled.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    auto made = InstanceBuilder().SetApplicationName("lesson42 feature sets").SetValidation(FRG::Test::ValidationLayerAvailable()).Build();
    REQUIRE_MESSAGE(made, (made ? "" : made.GetError().Detail()));
    const Instance& instance = *made;
    const VkPhysicalDevice gpu = instance.EnumeratePhysicalDevices().at(0);
    {
        DeviceFeatureSet set;
        set.DescriptorIndexing();
        DeviceBuilder builder;
        builder.SetPresentRequired(false);
        REQUIRE(set.ApplyTo(builder, gpu));
        auto device = builder.Build(instance);
        REQUIRE_MESSAGE(device, (device ? "" : device.GetError().Detail()));
        CHECK_FALSE(device->EnabledFeatures().descriptorIndexing);            // the setter was never called
        CHECK(MissingDescriptorIndexing(device->EnabledVulkan12Features()).empty());
        auto table = BindlessTable::Create(*device, 4u, 2u);
        CHECK_MESSAGE(table, (table ? "" : table.GetError().Detail()));
    }
    {
        DeviceFeatureSet five;   // all but the last
        five.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
            .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingPartiallyBound)
            .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingSampledImageUpdateAfterBind)
            .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingUpdateUnusedWhilePending)
            .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingVariableDescriptorCount);
        DeviceBuilder builder;
        builder.SetPresentRequired(false);
        REQUIRE(five.ApplyTo(builder, gpu));
        auto device = builder.Build(instance);
        REQUIRE_MESSAGE(device, (device ? "" : device.GetError().Detail()));
        auto table = BindlessTable::Create(*device, 4u, 2u);
        REQUIRE_FALSE(table.HasValue());
        CHECK(table.GetError().Code() == FRG::Core::ErrorCode::FeatureUnsupported);
        CHECK_MESSAGE(table.GetError().Detail().find("the device was made without shaderSampledImageArrayNonUniformIndexing:") != std::string::npos,
                      table.GetError().Detail());
        CHECK(table.GetError().Detail().find("DeviceFeatureSet::DescriptorIndexing()") != std::string::npos);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A set with a variable count holds that many descriptors",
         "A bindless layout declares its largest size; the set is allocated with the size it really needs, through "
         "VkDescriptorSetVariableDescriptorCountAllocateInfo. Without it the variable binding has 0 descriptors, and "
         "every write into it is outside the set.",
         "Chain a VkDescriptorSetVariableDescriptorCountAllocateInfo with the count to the allocate info, only when the "
         "count is not 0. A validation error that the binding has a "
         "descriptorCount of zero (VUID-VkWriteDescriptorSet-dstBinding-00316) means the count did not reach the driver.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = BindlessKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 8u)
                          .SetBindingFlags(RequiredBindingFlags()).AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)
                          .Build(kit->gpu.device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8u)
                        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT).Build(kit->gpu.device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout, 3u);
        REQUIRE(set);
        auto sampler = SamplerBuilder().Build(kit->gpu.device);
        REQUIRE(sampler);
        const Image t = SolidTexture(*kit, 1.f, 1.f, 1.f);
        const VkDescriptorImageInfo ii{sampler->Handle(), t.View(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w{}; w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w.dstSet = *set; w.dstBinding = 0u;
        w.dstArrayElement = 2u; w.descriptorCount = 1u; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w.pImageInfo = &ii;
        vkUpdateDescriptorSets(kit->gpu.device.Handle(), 1u, &w, 0u, nullptr);   // the last of 3
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Textures added to the table are read by their indices",
         "The point of a bindless table: one set holds every texture, and a shader picks one by number. A texture landing "
         "at the wrong index shows the wrong material - no error anywhere.",
         "Colours in the wrong order mean Add wrote the texture to an element other than the index it returned: the write's "
         "dstArrayElement is the index. A validation error means the table's layout, pool or the device's descriptor-"
         "indexing features disagree: partially bound, update after bind, and a pool made with the same flag.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = BindlessKit();
        auto table = BindlessTable::Create(kit->gpu.device, 8u, 2u);
        REQUIRE_MESSAGE(table, "no table: " << (table ? "" : table.GetError().Detail()));
        auto sampler = SamplerBuilder().SetFilter(Filter::Nearest).Build(kit->gpu.device);
        REQUIRE(sampler);
        const Image red = SolidTexture(*kit, 1.f, 0.f, 0.f), green = SolidTexture(*kit, 0.f, 1.f, 0.f), blue = SolidTexture(*kit, 0.f, 0.f, 1.f);
        const auto a = table->Add(red.View(), sampler->Handle()), b = table->Add(green.View(), sampler->Handle()), c = table->Add(blue.View(), sampler->Handle());
        REQUIRE((a && b && c));
        CHECK_MESSAGE((*a == 0u && *b == 1u && *c == 2u), "a fresh table gave indices " << *a << ", " << *b << ", " << *c << " - not 0, 1, 2");
        CHECK(table->Used() == 3u);
        auto outLayout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        REQUIRE((outLayout && sets));
        auto outSet = sets->Allocate(*outLayout);
        REQUIRE(outSet);
        Buffer out = FRG::Test::MakeBuffer(*kit, 3u * 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *outSet);
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_bindless_comp, std::vector<VkDescriptorSetLayout>{table->Layout(), outLayout->Handle()});
        compute.Dispatch(*kit, std::vector<VkDescriptorSet>{table->Handle(), *outSet}, 1u);
        float v[12];
        std::memcpy(v, out.MappedData(), sizeof v);
        const float want[12] = {1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1};
        bool ok = true;
        for (int k = 0; k < 12; ++k) ok = ok && std::abs(v[k] - want[k]) < 0.01f;
        CHECK_MESSAGE(ok, "the shader read (" << v[0] << "," << v[1] << "," << v[2] << ") (" << v[4] << "," << v[5] << "," << v[6] << ") ("
                      << v[8] << "," << v[9] << "," << v[10] << ") at indices 0, 1, 2 - not red, green, blue");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A full table refuses, and a removed index comes back after the frames in flight",
         "A table has a fixed number of slots. Refusing when full keeps a shader from reading past the array; giving a "
         "removed index out again only once no frame in flight can read it keeps a draw from showing another texture "
         "(Lesson 41).",
         "A fourth texture accepted means Add did not ask the slots. An index back before two EndFrames, with two frames "
         "in flight, means Remove freed it at once; one never back means EndFrame was not passed on to the slots.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = BindlessKit();
        auto table = BindlessTable::Create(kit->gpu.device, 3u, 2u);
        REQUIRE(table);
        CHECK(table->Capacity() == 3u);
        auto sampler = SamplerBuilder().Build(kit->gpu.device);
        REQUIRE(sampler);
        const Image t = SolidTexture(*kit, 1.f, 1.f, 1.f);
        for (int i = 0; i < 3; ++i) REQUIRE(table->Add(t.View(), sampler->Handle()));
        CHECK_MESSAGE(!table->Add(t.View(), sampler->Handle()), "a fourth texture was added to a table of three");
        CHECK(table->Remove(1u));
        CHECK_MESSAGE(!table->Remove(1u), "index 1 was removed twice");
        CHECK_MESSAGE(table->Used() == 2u, "Used() is " << table->Used() << " after removing one of three");
        CHECK_MESSAGE(table->Pending() == 1u, "Pending() is " << table->Pending() << " just after a Remove");
        CHECK_MESSAGE(!table->Add(t.View(), sampler->Handle()), "index 1 came back with no EndFrame at all");
        table->EndFrame();
        CHECK_MESSAGE(!table->Add(t.View(), sampler->Handle()), "index 1 came back after one EndFrame, with two frames in flight");
        table->EndFrame();
        const auto again = table->Add(t.View(), sampler->Handle());
        REQUIRE_MESSAGE(again, "index 1 did not come back after two EndFrames");
        CHECK_MESSAGE(*again == 1u, "the freed index 1 was not given out again; got " << *again);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
