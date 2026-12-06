/**
 * @file    Test78Robustness.cpp
 * @brief   Lesson 78. The device's robustness, a device made with it, the bytes a bounds check allows, descriptors with
 *          no resource, and all of it on the GPU.
 */
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test78Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/Robustness.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;

TEST_SUITE("L78")
{

namespace
{
/// A device with everything, its alignments 4 and 16 so that the rounding shows (the course's GPU has 1 and 1: Lesson
/// 78, Step 2).
RobustnessSupport Everything()
{
    RobustnessSupport s;
    s.robustBufferAccess = s.robustness2 = s.robustBufferAccess2 = s.robustImageAccess2 = s.nullDescriptor = true;
    s.storageAlignment = 4u;
    s.uniformAlignment = 16u;
    return s;
}

/// One write of @p count descriptors of @p type, its infos given.
VkWriteDescriptorSet Write(VkDescriptorType type, uint32_t count, const VkDescriptorBufferInfo* buffers,
                           const VkDescriptorImageInfo* images = nullptr, const VkBufferView* views = nullptr)
{
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstBinding = 0u;
    w.descriptorCount = count;
    w.descriptorType = type;
    w.pBufferInfo = buffers;
    w.pImageInfo = images;
    w.pTexelBufferView = views;
    return w;
}

bool Mentions(const std::vector<std::string>& problems, size_t k, const char* text)
{
    return k < problems.size() && problems[k].find(text) != std::string::npos;
}

/// A stand-in for a real handle: never used, only compared with VK_NULL_HANDLE.
template <typename H>
H Fake(uintptr_t n)
{
    H h{};
    std::memcpy(&h, &n, sizeof(n) < sizeof(h) ? sizeof(n) : sizeof(h));
    return h;
}

/// What ValidateNullDescriptors makes of @p writes: 0, nothing reported; 1, something reported. A call that reads
/// through one of the null pointers never returns: the test framework reports the access violation as this test's
/// crash, and the run ends there.
int NullInfosOutcome(std::span<const VkWriteDescriptorSet> writes)
{
    return ValidateNullDescriptors(writes, false).empty() ? 0 : 1;
}
} // namespace

FRG_TEST("The device's robustness is what Vulkan reports for it",
         "A program decides what to ask for from this. Lesson 78, Step 2 found the course's GPU with all of it; a GPU "
         "without VK_EXT_robustness2 has only robustBufferAccess to offer, and its three features must say so.",
         "The extension asked for by name; VkPhysicalDeviceRobustness2FeaturesEXT in the pNext of "
         "vkGetPhysicalDeviceFeatures2 and its properties in that of vkGetPhysicalDeviceProperties2, only with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice physical = gpu.device.PhysicalHandle();
        const RobustnessSupport s = QueryRobustness(physical);
        VkPhysicalDeviceFeatures core;
        vkGetPhysicalDeviceFeatures(physical, &core);
        CHECK(s.robustBufferAccess == (core.robustBufferAccess == VK_TRUE));
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_ROBUSTNESS_2_EXTENSION_NAME) == 0;
        CHECK(s.robustness2 == has);
        if (has)
        {
            VkPhysicalDeviceRobustness2FeaturesEXT r2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &r2};
            vkGetPhysicalDeviceFeatures2(physical, &f2);
            CHECK(s.robustBufferAccess2 == (r2.robustBufferAccess2 == VK_TRUE));
            CHECK(s.robustImageAccess2 == (r2.robustImageAccess2 == VK_TRUE));
            CHECK(s.nullDescriptor == (r2.nullDescriptor == VK_TRUE));
            VkPhysicalDeviceRobustness2PropertiesEXT p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_PROPERTIES_EXT};
            VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &p2};
            vkGetPhysicalDeviceProperties2(physical, &props);
            CHECK(s.storageAlignment == p2.robustStorageBufferAccessSizeAlignment);
            CHECK(s.uniformAlignment == p2.robustUniformBufferAccessSizeAlignment);
            CHECK((s.storageAlignment == 1u || s.storageAlignment == 4u));   // "This value must be either 1 or 4."
        }
        else
        {
            CHECK_FALSE((s.robustBufferAccess2 || s.robustImageAccess2 || s.nullDescriptor));
            CHECK(s.storageAlignment == 1u);
            CHECK(s.uniformAlignment == 1u);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Asking for nothing plans nothing",
         "Robustness costs on some GPUs; the specification says the extension's requirements \"should only be enabled "
         "when truly necessary\". A plan that enabled any of it unasked would cost every program.",
         "Each feature of the plan from the request; the extension only for one of its three.")
{
    Result<RobustnessPlan> p = PlanRobustness(Everything(), {});
    REQUIRE(p);
    CHECK_FALSE((p->robustBufferAccess || p->robustBufferAccess2 || p->robustImageAccess2 || p->nullDescriptor));
    CHECK_FALSE(p->needsRobustness2);
    RobustnessRequest loose;
    loose.bufferAccess = true;
    Result<RobustnessPlan> q = PlanRobustness(Everything(), loose);
    REQUIRE(q);
    CHECK(q->robustBufferAccess);
    CHECK_FALSE(q->needsRobustness2);   // Vulkan 1.0's feature: no extension
}

FRG_TEST("robustBufferAccess2 brings robustBufferAccess with it",
         "Vulkan requires it: Lesson 78 measured the layer reporting "
         "VUID-VkPhysicalDeviceRobustness2FeaturesKHR-robustBufferAccess2-04000 for robustBufferAccess2 alone.",
         "robustBufferAccess is planned for bufferAccess or bufferAccess2.")
{
    RobustnessRequest r;
    r.bufferAccess2 = true;
    Result<RobustnessPlan> p = PlanRobustness(Everything(), r);
    REQUIRE(p);
    CHECK(p->robustBufferAccess);
    CHECK(p->robustBufferAccess2);
    CHECK(p->needsRobustness2);
    CHECK_FALSE(p->robustImageAccess2);
}

FRG_TEST("Null descriptors alone need the extension, and not robustBufferAccess",
         "A null descriptor's reads and writes are defined without robustness: \"Accesses to null descriptors have "
         "well-defined behavior, and do not rely on robustness.\"",
         "needsRobustness2 for robustBufferAccess2, robustImageAccess2 or nullDescriptor.")
{
    RobustnessRequest r;
    r.nullDescriptor = true;
    Result<RobustnessPlan> p = PlanRobustness(Everything(), r);
    REQUIRE(p);
    CHECK(p->nullDescriptor);
    CHECK(p->needsRobustness2);
    CHECK_FALSE(p->robustBufferAccess);
    RobustnessRequest images;
    images.imageAccess2 = true;
    Result<RobustnessPlan> q = PlanRobustness(Everything(), images);
    REQUIRE(q);
    CHECK(q->needsRobustness2);
    CHECK_FALSE(q->robustBufferAccess);
}

FRG_TEST("A feature the device lacks is refused, every one named",
         "A device asked for a feature it lacks is not made: vkCreateDevice fails. Refused here, the program learns "
         "which, all at once, and can ask for less.",
         "FeatureUnsupported, \"the device lacks \" and the names in the plan's order, joined by \", \".")
{
    RobustnessSupport s;
    s.robustBufferAccess = true;   // a GPU without VK_EXT_robustness2
    RobustnessRequest r;
    r.bufferAccess2 = r.nullDescriptor = true;
    Result<RobustnessPlan> p = PlanRobustness(s, r);
    REQUIRE_FALSE(p);
    CHECK(p.GetError().Code() == ErrorCode::FeatureUnsupported);
    CHECK(p.GetError().Detail() == "the device lacks robustBufferAccess2, nullDescriptor");
    RobustnessSupport none;
    RobustnessRequest loose;
    loose.bufferAccess = true;
    Result<RobustnessPlan> q = PlanRobustness(none, loose);
    REQUIRE_FALSE(q);
    CHECK(q.GetError().Detail() == "the device lacks robustBufferAccess");
}

FRG_TEST("A plan is chained into the builder only as far as it goes",
         "The extension and its structure for a plan without them would enable what was not asked for; a "
         "VkPhysicalDeviceFeatures2 for a plan without robustBufferAccess would take the one place a program has for "
         "its own Vulkan 1.0 features.",
         "chain.core and robustBufferAccess for robustBufferAccess; chain.robustness2, its three features and "
         "AddRequiredExtension for needsRobustness2.")
{
    // AddExtensionStruct asserts on the same structure given twice (FRG_ASSERT): recorded here, so that such a mistake
    // fails this test instead of stopping the run.
    FRG::Test::ExpectAssertions assertions;
    {
        DeviceBuilder b;
        RobustnessChain chain;
        RobustnessPlan plan;
        plan.nullDescriptor = plan.needsRobustness2 = true;
        ApplyRobustness(b, plan, chain);
        REQUIRE(b.Desc().extensionStructs.size() == 1u);
        CHECK(b.Desc().extensionStructs[0] == &chain.robustness2);
        CHECK(chain.robustness2.nullDescriptor == VK_TRUE);
        CHECK(chain.robustness2.robustBufferAccess2 == VK_FALSE);
        REQUIRE(b.Desc().requiredExtensions.size() == 1u);
        CHECK(b.Desc().requiredExtensions[0] == VK_EXT_ROBUSTNESS_2_EXTENSION_NAME);
    }
    {
        DeviceBuilder b;
        RobustnessChain chain;
        RobustnessPlan plan;
        plan.robustBufferAccess = plan.robustBufferAccess2 = plan.robustImageAccess2 = plan.needsRobustness2 = true;
        ApplyRobustness(b, plan, chain);
        REQUIRE(b.Desc().extensionStructs.size() == 2u);
        CHECK(b.Desc().extensionStructs[0] == &chain.core);
        CHECK(chain.core.features.robustBufferAccess == VK_TRUE);
        CHECK(chain.robustness2.robustBufferAccess2 == VK_TRUE);
        CHECK(chain.robustness2.robustImageAccess2 == VK_TRUE);
        CHECK(chain.robustness2.nullDescriptor == VK_FALSE);
    }
    {
        DeviceBuilder b;
        RobustnessChain chain;
        ApplyRobustness(b, RobustnessPlan{}, chain);
        CHECK(b.Desc().extensionStructs.empty());
        CHECK(b.Desc().requiredExtensions.empty());
    }
    CHECK_MESSAGE(assertions.fired.empty(), "AddExtensionStruct asserted: "
                                                << (assertions.fired.empty() ? std::string() : assertions.fired[0].message)
                                                << ". Is one structure given to it twice?");
}

FRG_TEST("A bounds check reaches the range rounded up to the alignment",
         "The specification: the range \"is rounded up to\" a multiple of robustStorageBufferAccessSizeAlignment \"when "
         "used for bounds-checking\". On a GPU with 4, a range of 18 bytes lets a shader read bytes 18 and 19 too.",
         "VK_WHOLE_SIZE is the rest of the buffer from the offset; then up to the next multiple of the alignment.")
{
    CHECK(RobustRangeBytes(128u, 0u, 18u, 4u) == 20u);
    CHECK(RobustRangeBytes(128u, 0u, 16u, 4u) == 16u);   // already a multiple
    CHECK(RobustRangeBytes(128u, 0u, 18u, 1u) == 18u);   // the course's GPU: the range itself
    CHECK(RobustRangeBytes(128u, 0u, 1u, 256u) == 256u);
    CHECK(RobustRangeBytes(128u, 0u, 0u, 4u) == 0u);
}

FRG_TEST("VK_WHOLE_SIZE is the rest of the buffer from the offset",
         "A descriptor of VK_WHOLE_SIZE reaches to the end of its buffer, not 2^64 bytes, and not the buffer's whole "
         "size from wherever it starts.",
         "bufferBytes - offset, then rounded up as any range.")
{
    CHECK(RobustRangeBytes(128u, 16u, VK_WHOLE_SIZE, 4u) == 112u);
    CHECK(RobustRangeBytes(130u, 0u, VK_WHOLE_SIZE, 4u) == 132u);
    CHECK(RobustRangeBytes(128u, 128u, VK_WHOLE_SIZE, 4u) == 0u);
}

FRG_TEST("A null buffer is allowed with the feature, at offset 0 and VK_WHOLE_SIZE",
         "That is NullBufferInfo, the one form Vulkan allows (VUID-VkDescriptorBufferInfo-buffer-02999): Lesson 78 "
         "measured the layer silent for it, uniform and storage alike.",
         "A buffer of VK_NULL_HANDLE is looked at; with the feature, its offset and range are all that can be wrong.")
{
    const VkDescriptorBufferInfo none = NullBufferInfo();
    CHECK(none.buffer == VK_NULL_HANDLE);
    CHECK(none.offset == 0u);
    CHECK(none.range == VK_WHOLE_SIZE);
    const VkDescriptorBufferInfo infos[2] = {none, none};
    const VkWriteDescriptorSet writes[2] = {Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u, infos),
                                            Write(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1u, infos)};
    CHECK(ValidateNullDescriptors(writes, true).empty());
}

FRG_TEST("A null buffer without the feature is reported",
         "Lesson 78 measured layer 1.4.357 reporting VUID-VkDescriptorBufferInfo-buffer-02998 at vkUpdateDescriptorSets, "
         "for a uniform, a storage and a dynamic uniform buffer. With the call let through, the shader read zeros on the "
         "course's GPU, which is no promise for another; stopped, as the tests' messenger stops it, nothing is written.",
         "Without the feature, a buffer of VK_NULL_HANDLE is a problem, named by write and element, ending with 02998: "
         "uniform and storage, dynamic or not.")
{
    const VkDescriptorBufferInfo infos[2] = {{Fake<VkBuffer>(1u), 0u, 64u}, NullBufferInfo()};
    const VkWriteDescriptorSet writes[4] = {Write(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, infos),
                                            Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u, infos),
                                            Write(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1u, &infos[1]),
                                            Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1u, &infos[1])};
    const std::vector<std::string> p = ValidateNullDescriptors(writes, false);
    REQUIRE(p.size() == 3u);
    CHECK(Mentions(p, 0u, "write 1, element 1: "));
    CHECK(Mentions(p, 0u, "VUID-VkDescriptorBufferInfo-buffer-02998"));
    CHECK(Mentions(p, 1u, "write 2, element 0: "));
    CHECK(Mentions(p, 2u, "write 3, element 0: "));
}

FRG_TEST("A null buffer at an offset, or with a range, is reported even with the feature",
         "There is no buffer for an offset or a range to be in. Lesson 78 measured the layer reporting "
         "VUID-VkDescriptorBufferInfo-buffer-02999 for both, with the feature on.",
         "Offset not 0 or range not VK_WHOLE_SIZE: a problem naming both, ending with 02999.")
{
    const VkDescriptorBufferInfo infos[2] = {{VK_NULL_HANDLE, 16u, VK_WHOLE_SIZE}, {VK_NULL_HANDLE, 0u, 64u}};
    const VkWriteDescriptorSet write = Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u, infos);
    const std::vector<std::string> p = ValidateNullDescriptors(std::span(&write, 1u), true);
    REQUIRE(p.size() == 2u);
    CHECK(Mentions(p, 0u, "element 0"));
    CHECK(Mentions(p, 0u, "not 16 and VK_WHOLE_SIZE"));
    CHECK(Mentions(p, 1u, "not 0 and 64"));
    CHECK(Mentions(p, 1u, "VUID-VkDescriptorBufferInfo-buffer-02999"));
    const std::vector<std::string> q = ValidateNullDescriptors(std::span(&write, 1u), false);
    CHECK(q.size() == 4u);   // without the feature, each element has both problems
}

FRG_TEST("Images and texel buffers need the feature; an input attachment never may be null",
         "Lesson 78 measured each: a sampled image or a combined image sampler with no view, 02997; a texel buffer with "
         "no view, 02995; an input attachment with no view, 07683, with the feature on as well.",
         "Image views of VK_NULL_HANDLE for the three image types, and texel buffer views, without the feature; input "
         "attachments always.")
{
    const VkDescriptorImageInfo image{VK_NULL_HANDLE, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    const VkBufferView view = VK_NULL_HANDLE;
    const VkWriteDescriptorSet writes[6] = {
        Write(VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, nullptr, &image),
        Write(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, nullptr, &image),
        Write(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, nullptr, &image),
        Write(VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1u, nullptr, nullptr, &view),
        Write(VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1u, nullptr, nullptr, &view),
        Write(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1u, nullptr, &image)};
    const std::vector<std::string> off = ValidateNullDescriptors(writes, false);
    REQUIRE(off.size() == 6u);
    CHECK(Mentions(off, 0u, "02997"));
    CHECK(Mentions(off, 1u, "02997"));
    CHECK(Mentions(off, 2u, "02997"));
    CHECK(Mentions(off, 3u, "02995"));
    CHECK(Mentions(off, 4u, "02995"));
    CHECK(Mentions(off, 5u, "07683"));
    const std::vector<std::string> on = ValidateNullDescriptors(writes, true);
    REQUIRE(on.size() == 1u);
    CHECK(Mentions(on, 0u, "write 5, element 0: "));
    CHECK(Mentions(on, 0u, "07683"));
}

FRG_TEST("Descriptors with real resources are never reported",
         "Only VK_NULL_HANDLE is this check's business: a real buffer's offset and range are checked by the layer "
         "against the buffer, which this check cannot see.",
         "Each info is looked at only when its handle is VK_NULL_HANDLE; a sampler has none to look at.")
{
    const VkDescriptorBufferInfo buffer{Fake<VkBuffer>(1u), 16u, 64u};
    const VkDescriptorImageInfo image{VK_NULL_HANDLE, Fake<VkImageView>(2u), VK_IMAGE_LAYOUT_GENERAL};
    const VkBufferView view = Fake<VkBufferView>(3u);
    const VkDescriptorImageInfo sampler{VK_NULL_HANDLE, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    const VkWriteDescriptorSet writes[5] = {Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, &buffer),
                                            Write(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, nullptr, &image),
                                            Write(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1u, nullptr, &image),
                                            Write(VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1u, nullptr, nullptr, &view),
                                            Write(VK_DESCRIPTOR_TYPE_SAMPLER, 1u, nullptr, &sampler)};
    CHECK(ValidateNullDescriptors(writes, false).empty());
}

FRG_TEST("A write with no array of infos for its type is not looked at",
         "Such a write is already wrong in another way, which the layer reports (for buffers, "
         "VUID-VkWriteDescriptorSet-descriptorType-00324: pBufferInfo must point to descriptorCount infos). The check "
         "must not read through the null pointer to find out: a program that makes this mistake would crash in it.",
         "Look at an element's info only when the write's array for its type is not null.")
{
    const VkWriteDescriptorSet writes[4] = {Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u, nullptr),
                                            Write(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1u, nullptr),
                                            Write(VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, nullptr),
                                            Write(VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1u, nullptr)};
    const int outcome = NullInfosOutcome(writes);
    CHECK_MESSAGE(outcome != 1, "ValidateNullDescriptors reported a write whose array of infos is null");
}

FRG_TEST("On the GPU: past the range reads 0, a write there is dropped, a null descriptor reads 0",
         "Lesson 78 measured the course's GPU without robustness reading past the range what was in the buffer. A "
         "device made with the plan must give zeros and drop the writes, and the layer must accept the null "
         "descriptor.",
         "PlanRobustness for bufferAccess2 and nullDescriptor; ApplyRobustness into the device's builder; a range of 16 "
         "bytes of a 128-byte buffer, and a NullBufferInfo.")
{
    FRG_REQUIRE_GPU();
    RobustnessRequest request;
    request.bufferAccess2 = request.nullDescriptor = true;
    RobustnessPlan plan;
    {
        // The GPU the tests' builder chooses, asked first: the plan is made against it.
        FRG::Test::Gpu probe = FRG::Test::MakeGpu();
        Result<RobustnessPlan> planned = PlanRobustness(QueryRobustness(probe.device.PhysicalHandle()), request);
        FRG_REQUIRE_GPU_SUPPORT(planned || planned.GetError().Code() != ErrorCode::FeatureUnsupported,
                                "the GPU lacks robustBufferAccess2 or nullDescriptor");
        REQUIRE_MESSAGE(planned, (planned ? "" : planned.GetError().Detail()));
        plan = *planned;
    }
    {
        // First into a builder that is never built: a FRG_ASSERT in AddExtensionStruct (one structure given twice) fails
        // this test here, instead of stopping the run when the real builder is given the same.
        FRG::Test::ExpectAssertions assertions;
        DeviceBuilder dry;
        RobustnessChain chain;
        ApplyRobustness(dry, plan, chain);
        REQUIRE_MESSAGE(assertions.fired.empty(), "AddExtensionStruct asserted: "
                                                      << (assertions.fired.empty() ? std::string() : assertions.fired[0].message)
                                                      << ". Is one structure given to it twice?");
    }
    const FRG::Test::ValidationWatch watch;
    {
        RobustnessChain chain;   // lives until the device is made, and past it
        auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) { ApplyRobustness(b, plan, chain); });
        const VkDevice d = kit->gpu.device.Handle();
        Buffer data = FRG::Test::MakeBuffer(*kit, 128u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        Buffer out = FRG::Test::MakeBuffer(*kit, 66u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        std::vector<uint32_t> words(32u);
        for (uint32_t i = 0; i < 32u; ++i) words[i] = i + 1u;
        std::memcpy(data.MappedData(), words.data(), 128u);
        std::memset(out.MappedData(), 0xEE, 66u * 4u);
        VkDescriptorSetLayoutBinding bindings[3];
        for (uint32_t k = 0; k < 3u; ++k) bindings[k] = {k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = 3u;
        li.pBindings = bindings;
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorSetLayout(d, &li, nullptr, &setLayout) == VK_SUCCESS);
        const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3u};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets = 1u;
        pi.poolSizeCount = 1u;
        pi.pPoolSizes = &size;
        VkDescriptorPool pool = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorPool(d, &pi, nullptr, &pool) == VK_SUCCESS);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = pool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &setLayout;
        VkDescriptorSet set = VK_NULL_HANDLE;
        REQUIRE(vkAllocateDescriptorSets(d, &dai, &set) == VK_SUCCESS);
        const VkDescriptorBufferInfo infos[3] = {{data.Handle(), 0u, 16u}, {out.Handle(), 0u, VK_WHOLE_SIZE}, NullBufferInfo()};
        VkWriteDescriptorSet writes[3];
        for (uint32_t k = 0; k < 3u; ++k)
        {
            writes[k] = Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, &infos[k]);
            writes[k].dstSet = set;
            writes[k].dstBinding = k;
        }
        CHECK(ValidateNullDescriptors(writes, true).empty());
        vkUpdateDescriptorSets(d, 3u, writes, 0u, nullptr);
        {
            const FRG::Test::RawCompute bounds(d, test78::k_bounds_comp, setLayout);
            bounds.Dispatch(*kit, set, 1u);
        }
        const std::vector<uint32_t> r = FRG::Test::Words(out, 66u);
        for (uint32_t i = 0; i < 4u; ++i) CHECK(r[i] == i + 1u);
        uint32_t past = 0u, empty = 0u;
        for (uint32_t i = 4u; i < 32u; ++i) past += r[i] == 0u ? 1u : 0u;
        for (uint32_t i = 32u; i < 64u; ++i) empty += r[i] == 0u ? 1u : 0u;
        CHECK_MESSAGE(past == 28u, past << " of the 28 words past the range read as 0");
        CHECK_MESSAGE(empty == 32u, empty << " of the 32 words of the null descriptor read as 0");
        CHECK_MESSAGE(r[64] == 4u, "length() of a range of 16 bytes was " << r[64]);
        CHECK_MESSAGE(r[65] == 0u, "length() of a null descriptor was " << r[65]);
        // On the course's GPU a write past the range was dropped with no robustness at all (Lesson 78, Step 2), so this
        // check holds there either way: the reads past the range are what tell whether the plan was applied.
        CHECK_MESSAGE(FRG::Test::Words(data, 32u)[20] == 21u, "the write past the range reached the buffer");
        vkDestroyDescriptorPool(d, pool, nullptr);
        vkDestroyDescriptorSetLayout(d, setLayout, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
