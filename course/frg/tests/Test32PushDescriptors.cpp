/**
 * @file    Test32PushDescriptors.cpp
 * @brief   Lesson 32. Dynamic offsets, push descriptors and descriptor copies.
 * @details In build order: the dynamic-offset arithmetic and its check, a set bound at two offsets on the GPU, the push
 *          set layout's rules and a push on the GPU, then the copy's check and a copy on the GPU. Every GPU test is judged
 *          by fill.comp, which fills the buffer the set points it at.
 */
#include "RawCompute.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorCommands.hpp>
#include <Resources/Image.hpp>
#include <algorithm>
#include <cstring>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;

TEST_SUITE("L32")
{

static DescriptorBinding Binding(uint32_t index, VkDescriptorType type, uint32_t count = 1u)
{
    DescriptorBinding b;
    b.binding = index; b.type = type; b.count = count;
    b.stages = VK_SHADER_STAGE_COMPUTE_BIT;
    return b;
}
static bool Says(const std::vector<std::string>& problems, const char* text)
{
    return std::any_of(problems.begin(), problems.end(), [&](const std::string& p) { return p.find(text) != std::string::npos; });
}
static VkPhysicalDeviceLimits Limits(VkDeviceSize uniformAlignment, VkDeviceSize storageAlignment)
{
    VkPhysicalDeviceLimits l{};
    l.minUniformBufferOffsetAlignment = uniformAlignment;
    l.minStorageBufferOffsetAlignment = storageAlignment;
    return l;
}

// ------------------------------------------------------------------ dynamic offsets

FRG_TEST("Only the two dynamic buffer types take dynamic offsets",
         "A dynamic uniform buffer and a dynamic storage buffer take an offset each time the set is bound; every other "
         "type, the plain buffers included, takes none.",
         "Compare with VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC and VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, nothing else.")
{
    CHECK(IsDynamicBuffer(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC));
    CHECK(IsDynamicBuffer(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC));
    CHECK_FALSE(IsDynamicBuffer(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER));
    CHECK_FALSE(IsDynamicBuffer(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER));
    CHECK_FALSE(IsDynamicBuffer(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER));
}

FRG_TEST("A dynamic array binding takes one offset per element",
         "Vulkan's pDynamicOffsets has \"one element for each array element in each dynamic descriptor type binding\".",
         "Add each dynamic binding's count, not 1 per binding; plain buffers add nothing.")
{
    CHECK(CountDynamicOffsets({}) == 0u);
    CHECK(CountDynamicOffsets({Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER), Binding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)}) == 0u);
    CHECK(CountDynamicOffsets({Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC),
                               Binding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 3u),
                               Binding(2u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8u)}) == 4u);
}

FRG_TEST("A stride is the size rounded up to the alignment",
         "Slices of one buffer that a dynamic offset steps through must each start at a multiple of the alignment: a "
         "64-byte slice with an alignment of 256 takes 256.",
         "(size + alignment - 1) rounded down to a multiple of alignment; an alignment of 0 or 1 leaves the size as it is.")
{
    CHECK(DynamicStride(64u, 256u) == 256u);
    CHECK(DynamicStride(256u, 256u) == 256u);
    CHECK(DynamicStride(257u, 256u) == 512u);
    CHECK(DynamicStride(0u, 256u) == 0u);
    CHECK(DynamicStride(100u, 1u) == 100u);
    CHECK(DynamicStride(100u, 0u) == 100u);
}

FRG_TEST("Dynamic offsets are checked for their number and their alignment",
         "The validation layer (1.4.357) reports a wrong count (VUID 00359) and a misaligned offset at vkCmdBindDescriptorSets "
         "(Lesson 32, Steps 3 and 4): 01972 for a storage buffer, measured, and 01971 for a uniform buffer by the same "
         "rule. The check says the same without a GPU.",
         "Count first, and stop there if it is wrong: which offset belongs to which binding is then unknown. Each offset "
         "against the alignment of its own binding's type.")
{
    const std::vector<DescriptorBinding> layout = {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC),
                                                   Binding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)};
    const auto limits = Limits(256u, 64u);
    const uint32_t good[] = {512u, 64u};
    CHECK(ValidateDynamicOffsets(layout, good, limits).empty());
    const uint32_t one[] = {512u};
    CHECK(Says(ValidateDynamicOffsets(layout, one, limits), "00359"));
    CHECK(Says(ValidateDynamicOffsets(layout, one, limits), "1 given, 2 needed"));
    CHECK(Says(ValidateDynamicOffsets(layout, {}, limits), "00359"));
    const uint32_t uniformOff[] = {64u, 64u};    // 64 is a multiple of the storage alignment, not of the uniform one
    const auto u = ValidateDynamicOffsets(layout, uniformOff, limits);
    CHECK(Says(u, "01971"));
    CHECK_FALSE(Says(u, "01972"));
    const uint32_t storageOff[] = {256u, 32u};
    CHECK(Says(ValidateDynamicOffsets(layout, storageOff, limits), "01972"));
}

FRG_TEST("Dynamic offsets go to the bindings in order of binding number",
         "Vulkan takes the offsets \"ordered by the binding numbers in the descriptor set layouts; and within a binding "
         "array, elements are in order\", whatever order the bindings were declared in.",
         "Sort the dynamic bindings by number before pairing them with offsets; each element of an array takes the next "
         "offset.")
{
    // Declared storage first, uniform second; by number, the uniform buffer (binding 0) comes first.
    const std::vector<DescriptorBinding> layout = {Binding(5u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 2u),
                                                   Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC)};
    const auto limits = Limits(256u, 64u);
    const uint32_t inOrder[] = {256u, 64u, 128u};       // binding 0, then binding 5's elements 0 and 1
    CHECK(ValidateDynamicOffsets(layout, inOrder, limits).empty());
    const uint32_t declaredOrder[] = {64u, 128u, 256u}; // in the order declared: binding 0 would get 64
    const auto p = ValidateDynamicOffsets(layout, declaredOrder, limits);
    CHECK(Says(p, "binding 0"));
    CHECK(Says(p, "01971"));
}

namespace {
constexpr uint32_t kWords = 256u;   // fill.comp's dispatch of 4 groups of 64
Buffer OutputBuffer(FRG::Test::Kit& kit, VkDeviceSize bytes)
{
    Buffer b = FRG::Test::MakeBuffer(kit, bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    std::memset(b.MappedData(), 0, size_t(bytes));
    return b;
}
bool FilledAt(const Buffer& b, uint32_t firstWord)
{
    const auto v = FRG::Test::Words(b, firstWord + kWords);
    for (uint32_t i = 0; i < kWords; ++i) if (v[firstWord + i] != i * 7u + 1u) return false;
    return true;
}
bool Untouched(const Buffer& b, uint32_t firstWord)
{
    const auto v = FRG::Test::Words(b, firstWord + kWords);
    for (uint32_t i = 0; i < kWords; ++i) if (v[firstWord + i] != 0u) return false;
    return true;
}
// fill1.comp: fill.comp (RawCompute.hpp) reading set 1, so that a set bound at index 0 is not the one it reads.
// Compiled with glslangValidator -V --target-env vulkan1.3; it differs from k_fill_comp in one word, the DescriptorSet.
//   #version 450
//   layout(local_size_x = 64) in;
//   layout(set = 1, binding = 0) buffer Out { uint v[]; } outBuf;
//   void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * 7u + 1u; }
constexpr uint32_t k_fill1_comp[] = {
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
    0x00000022u, 0x00000001u, 0x00020013u, 0x00000002u, 0x00030021u, 0x00000003u, 0x00000002u, 0x00040015u,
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
} // namespace

FRG_TEST("One set bound at two dynamic offsets fills two slices of one buffer",
         "Written once, bound twice: the set names the buffer and a 1 KiB range, and each bind says where that range "
         "starts. A frame's per-object data in one buffer is the usual case.",
         "Slices unfilled: BindDescriptorSet did not pass the offsets (dynamicOffsetCount and pDynamicOffsets). A "
         "validation error at the bind names the offset count or its alignment. The set is bound at index 1, where "
         "fill1.comp reads it, over a decoy set bound at 0 and 1 first: the decoy's buffer filled means the set index "
         "did not reach vkCmdBindDescriptorSets as firstSet.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT)
                          .Build(kit->gpu.device);
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1u).Build(kit->gpu.device);
        REQUIRE((layout && sets));
        auto set = sets->Allocate(*layout);
        auto decoy = sets->Allocate(*layout);   // bound at 0 and 1 first: it stays at 1 unless the set replaces it there
        REQUIRE((set && decoy));
        const VkDeviceSize stride = DynamicStride(kWords * 4u, kit->gpu.device.Properties().limits.minStorageBufferOffsetAlignment);
        Buffer out = OutputBuffer(*kit, stride * 3u);
        DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, kWords * 4u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
            .Update(kit->gpu.device, *set);
        Buffer decoyOut = OutputBuffer(*kit, kWords * 4u);
        DescriptorWriter().WriteBuffer(0u, decoyOut.Handle(), 0u, kWords * 4u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)
            .Update(kit->gpu.device, *decoy);
        // Two sets of the same set layout: a set bound at the wrong index is valid Vulkan, and only the decoy shows it.
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), k_fill1_comp,
                                            std::vector<VkDescriptorSetLayout>{layout->Handle(), layout->Handle()});
        const uint32_t offsets[2] = {uint32_t(stride), uint32_t(stride * 2u)};
        for (const uint32_t& offset : offsets)
            REQUIRE(ValidateDynamicOffsets(layout->Bindings(), std::span<const uint32_t>(&offset, 1u),
                                           kit->gpu.device.Properties().limits).empty());
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            const VkDescriptorSet decoys[2] = {*decoy, *decoy};
            const uint32_t zeros[2] = {0u, 0u};
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, 2u, decoys, 2u, zeros);
            for (const uint32_t& offset : offsets) {
                BindDescriptorSet(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 1u, *set, std::span<const uint32_t>(&offset, 1u));
                vkCmdDispatch(cb, kWords / 64u, 1u, 1u);
            }
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
        });
        CHECK_MESSAGE(Untouched(out, 0u), "the first slice was written: an offset of 0 was used");
        CHECK_MESSAGE(FilledAt(out, uint32_t(stride / 4u)), "the slice at the first dynamic offset was not filled");
        CHECK_MESSAGE(FilledAt(out, uint32_t(stride * 2u / 4u)), "the slice at the second dynamic offset was not filled");
        CHECK_MESSAGE(Untouched(decoyOut, 0u), "the decoy set, bound at index 1 first, was filled: the set was bound at another index");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ push descriptors

FRG_TEST("A push set layout's rules are checked before Vulkan sees it",
         "A push set layout must say so in its flags and not be host-only (VUID 04590), cannot hold dynamic buffers "
         "(00280), inline uniform blocks (02208) or mutable descriptors (04591), nor update-after-bind or variable-count "
         "bindings (03003), and holds no more than "
         "maxPushDescriptors descriptors in all (00281). The validation layer (1.4.357) reported 00280 and 00281 at "
         "vkCreateDescriptorSetLayout (Lesson 32, Step 6): under the tests' messenger the call stops there, and let "
         "through, the driver made the set layout anyway.",
         "One message per rule, each with its VUID; none for a set layout that keeps them all. The total adds every "
         "binding's count, arrays included.")
{
    const auto plain = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    CHECK(Says(ValidatePushDescriptorLayout(plain.Desc(), 32u), "PUSH_DESCRIPTOR_BIT"));
    const auto good = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT, 31u)
                          .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    CHECK(ValidatePushDescriptorLayout(good.Desc(), 32u).empty());
    CHECK(Says(ValidatePushDescriptorLayout(good.Desc(), 31u), "00281"));
    const auto dynamic = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT)
                             .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    const auto d = ValidatePushDescriptorLayout(dynamic.Desc(), 32u);
    CHECK(Says(d, "00280"));
    CHECK(Says(d, "binding 0"));
    const auto types = DescriptorSetLayoutBuilder().AddBinding(2u, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, VK_SHADER_STAGE_COMPUTE_BIT, 16u)
                           .AddBinding(3u, VK_DESCRIPTOR_TYPE_MUTABLE_EXT, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    const auto t = ValidatePushDescriptorLayout(types.Desc(), 32u);
    CHECK(Says(t, "binding 2 is an inline uniform block"));
    CHECK(Says(t, "02208"));
    CHECK(Says(t, "binding 3 is a mutable descriptor"));
    CHECK(Says(t, "04591"));
    CHECK_FALSE(Says(t, "00280"));
    const auto hostOnly = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                              .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR |
                                        VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT);
    const auto h = ValidatePushDescriptorLayout(hostOnly.Desc(), 32u);
    CHECK(h.size() == 1u);
    CHECK(Says(h, "04590"));
    const auto bindingFlags = DescriptorSetLayoutBuilder()
                                  .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                                  .SetBindingFlags(VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT)
                                  .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                                  .SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT)
                                  .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
    const auto f = ValidatePushDescriptorLayout(bindingFlags.Desc(), 32u);
    CHECK(f.size() == 1u);                    // partially bound is not one of the flags 03003 names
    CHECK(Says(f, "binding 0 has an update-after-bind"));
    CHECK(Says(f, "03003"));
}

FRG_TEST("The push descriptor limit is read from the device",
         "maxPushDescriptors is at least 32 on a device with VK_KHR_push_descriptor (the specification's minimum), and "
         "is read with vkGetPhysicalDeviceProperties2.",
         "0 means the VkPhysicalDevicePushDescriptorPropertiesKHR structure never reached vkGetPhysicalDeviceProperties2's "
         "pNext, or its sType is wrong.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME); });
    CHECK(MaxPushDescriptors(kit->gpu.device) >= 32u);
}

FRG_TEST("Pushed descriptors reach the shader with no set at all",
         "A push set layout's descriptors are recorded into the command buffer itself: no pool, no set, no "
         "vkUpdateDescriptorSets. fill.comp fills the buffer pushed.",
         "Nothing filled: the writes did not reach vkCmdPushDescriptorSetKHR (MakeWrites, then the push with the set "
         "number). FeatureUnsupported: the function was not found with vkGetDeviceProcAddr. A push of an empty writer "
         "must be refused with InvalidArgument before anything is recorded: Vulkan needs at least one write.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddRequiredExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME); });
        const auto builder = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                                 .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
        REQUIRE(ValidatePushDescriptorLayout(builder.Desc(), MaxPushDescriptors(kit->gpu.device)).empty());
        auto layout = builder.Build(kit->gpu.device);
        REQUIRE(layout);
        Buffer out = OutputBuffer(*kit, kWords * 4u);
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_fill_comp, layout->Handle());
        const DescriptorWriter nothing;
        DescriptorWriter writer;
        writer.WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.pipeline);
            const auto refused = PushDescriptors(kit->gpu.device, cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, nothing);
            CHECK_MESSAGE(!refused, "a push of an empty writer was recorded: check for no writes, and return InvalidArgument");
            if (!refused) {
                CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
                CHECK(refused.GetError().Detail().find("arraylength") != std::string::npos);
            }
            REQUIRE(PushDescriptors(kit->gpu.device, cb, VK_PIPELINE_BIND_POINT_COMPUTE, compute.layout, 0u, writer));
            vkCmdDispatch(cb, kWords / 64u, 1u, 1u);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT);
        });
        CHECK_MESSAGE(FilledAt(out, 0u), "the shader did not fill the pushed buffer");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A push on a device without the extension is refused, naming it",
         "vkCmdPushDescriptorSetKHR is an extension's command: on a device made without VK_KHR_push_descriptor, "
         "vkGetDeviceProcAddr gives null, and calling it would crash.",
         "Check the pointer before calling it; FeatureUnsupported, with the extension and the call that enables it in "
         "the message.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
    DescriptorWriter writer;
    const auto pushed = PushDescriptors(kit->gpu.device, VK_NULL_HANDLE, VK_PIPELINE_BIND_POINT_COMPUTE, VK_NULL_HANDLE, 0u, writer);
    REQUIRE_FALSE(pushed);
    CHECK(pushed.GetError().Code() == ErrorCode::FeatureUnsupported);
    CHECK(pushed.GetError().Detail().find("VK_KHR_push_descriptor") != std::string::npos);
    CHECK(pushed.GetError().Detail().find("AddRequiredExtension") != std::string::npos);
}

// ------------------------------------------------------------------ descriptor copies

FRG_TEST("A copy's rules are checked before Vulkan sees it",
         "Both bindings must be there with descriptors, the ranges within them, the types the same (VUID 02632), a "
         "SAMPLER destination without immutable samplers (02753), and within one set the two ranges apart (00349). The "
         "validation layer (1.4.357) did not report the last one, with the tests' messenger or with calls let through (Lesson 32, Step 8).",
         "One message per rule, each with its VUID. Stop after a missing binding or an empty copy: there is nothing to "
         "compare. Overlap only within one set, and only on the same binding.")
{
    const std::vector<DescriptorBinding> a = {Binding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4u), Binding(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)};
    const std::vector<DescriptorBinding> b = {Binding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u), Binding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC)};
    CHECK(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 2u, 0u, 0u, 2u}, false).empty());
    CHECK(Says(ValidateDescriptorCopy(a, b, DescriptorCopy{3u, 0u, 0u, 0u, 1u}, false), "00345"));
    CHECK(Says(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 0u, 7u, 0u, 1u}, false), "00347"));
    const std::vector<DescriptorBinding> empty = {Binding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0u)};
    CHECK(Says(ValidateDescriptorCopy(empty, b, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false), "12533"));
    CHECK(Says(ValidateDescriptorCopy(a, empty, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false), "12534"));
    CHECK(Says(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 0u, 0u, 0u, 0u}, false), "no descriptors"));
    CHECK(Says(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 3u, 0u, 0u, 2u}, false), "00346"));
    CHECK(Says(ValidateDescriptorCopy(a, b, DescriptorCopy{0u, 0u, 0u, 1u, 2u}, false), "00348"));
    CHECK(Says(ValidateDescriptorCopy(a, b, DescriptorCopy{1u, 0u, 1u, 0u, 1u}, false), "02632"));
    std::vector<DescriptorBinding> samplers = {Binding(0u, VK_DESCRIPTOR_TYPE_SAMPLER), Binding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)};
    std::vector<DescriptorBinding> fixed = samplers;
    fixed[0].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5A})};
    fixed[1].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5B})};
    CHECK(Says(ValidateDescriptorCopy(samplers, fixed, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false), "02753"));
    CHECK(ValidateDescriptorCopy(fixed, samplers, DescriptorCopy{0u, 0u, 0u, 0u, 1u}, false).empty());   // from them: fine
    CHECK(ValidateDescriptorCopy(samplers, fixed, DescriptorCopy{1u, 0u, 1u, 0u, 1u}, false).empty());   // 02753 is SAMPLER only
    CHECK(Says(ValidateDescriptorCopy(a, a, DescriptorCopy{0u, 0u, 0u, 1u, 2u}, true), "00349"));
    CHECK(ValidateDescriptorCopy(a, a, DescriptorCopy{0u, 0u, 0u, 2u, 2u}, true).empty());          // apart: fine
    CHECK(ValidateDescriptorCopy(a, a, DescriptorCopy{0u, 0u, 0u, 1u, 2u}, false).empty());         // two sets: fine
    const std::vector<DescriptorBinding> pair = {Binding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u), Binding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u)};
    CHECK(ValidateDescriptorCopy(pair, pair, DescriptorCopy{0u, 0u, 1u, 0u, 1u}, true).empty());   // one set, two bindings: apart
}

FRG_TEST("A copy carries what one set says into another",
         "Set A is written with a buffer; set B, never written, is given A's descriptor by a copy, and fill.comp through "
         "B fills A's buffer.",
         "Nothing filled: the copy's source and destination, or its bindings and elements, did not reach "
         "VkCopyDescriptorSet, or CopyDescriptors passed the copies as writes. MakeDescriptorCopy: srcBinding, "
         "srcArrayElement, dstBinding, dstArrayElement and descriptorCount, each from its own field of the copy.")
{
    FRG_REQUIRE_GPU();
    {   // first, the structure Vulkan reads: each of five different numbers in its own field
        const auto srcSet = reinterpret_cast<VkDescriptorSet>(uintptr_t{0xA}), dstSet = reinterpret_cast<VkDescriptorSet>(uintptr_t{0xB});
        const VkCopyDescriptorSet made = MakeDescriptorCopy(srcSet, dstSet, DescriptorCopy{1u, 2u, 3u, 4u, 5u});
        CHECK(made.sType == VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET);
        CHECK(made.srcSet == srcSet);
        CHECK(made.srcBinding == 1u);
        CHECK(made.srcArrayElement == 2u);
        CHECK(made.dstSet == dstSet);
        CHECK(made.dstBinding == 3u);
        CHECK(made.dstArrayElement == 4u);
        CHECK(made.descriptorCount == 5u);
    }
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .Build(kit->gpu.device);
        auto sets = DescriptorAllocatorBuilder().Build(kit->gpu.device);
        REQUIRE((layout && sets));
        auto a = sets->Allocate(*layout);
        auto b = sets->Allocate(*layout);
        REQUIRE((a && b));
        Buffer out = OutputBuffer(*kit, kWords * 4u);
        DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *a);
        const DescriptorCopy copy{0u, 0u, 0u, 0u, 1u};
        REQUIRE(ValidateDescriptorCopy(layout->Bindings(), layout->Bindings(), copy, false).empty());
        const VkCopyDescriptorSet made = MakeDescriptorCopy(*a, *b, copy);
        CHECK(made.sType == VK_STRUCTURE_TYPE_COPY_DESCRIPTOR_SET);
        CHECK(made.srcSet == *a);
        CHECK(made.dstSet == *b);
        CHECK(made.descriptorCount == 1u);
        CopyDescriptors(kit->gpu.device, *a, *b, std::span<const DescriptorCopy>(&copy, 1u));
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_fill_comp, layout->Handle());
        compute.Dispatch(*kit, *b, kWords / 64u);
        CHECK_MESSAGE(FilledAt(out, 0u), "fill.comp through the copied set did not fill set A's buffer");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
