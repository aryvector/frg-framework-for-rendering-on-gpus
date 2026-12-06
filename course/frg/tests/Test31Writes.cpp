/**
 * @file    Test31Writes.cpp
 * @brief   Lesson 31. Descriptor writes: checked against the set layout's bindings, collected by DescriptorWriter, and
 *          applied to a set that a shader then reads.
 * @details In build order: the check of the writes (no GPU), the writes as Vulkan reads them, Planned and Reset, then
 *          Update on the GPU, judged by what the shader reads through the set.
 */
#include "RawCompute.hpp"
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include "TestSupport.hpp"
#include <utility>
#include <Descriptors/DescriptorSetLayout.hpp>

using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;

TEST_SUITE("L31")
{

static DescriptorBinding Binding(uint32_t index, VkDescriptorType type, uint32_t count = 1u)
{
    DescriptorBinding b;
    b.binding = index; b.type = type; b.count = count;
    b.stages = VK_SHADER_STAGE_FRAGMENT_BIT;
    return b;
}
static PlannedWrite Write(uint32_t binding, VkDescriptorType type,
                          uint32_t count = 1u, uint32_t element = 0u)
{
    PlannedWrite w;
    w.binding = binding; w.type = type; w.count = count; w.arrayElement = element;
    return w;
}

static bool Says(const std::vector<std::string>& problems, const char* text)
{
    return std::any_of(problems.begin(), problems.end(), [&](const std::string& p) { return p.find(text) != std::string::npos; });
}

FRG_TEST("A matching set of writes is accepted",
         "The ordinary case, and the one that says what success looks like.",
         "Every binding written once, with the right type: no message at all.")
{
    const std::vector<DescriptorBinding> layout = {
        Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
        Binding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)};
    const std::vector<PlannedWrite> writes = {
        Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
        Write(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)};
    CHECK(ValidateDescriptorWrites(layout, writes).empty());
}

FRG_TEST("Writing a binding the set layout does not declare is reported",
         "Usually a leftover from an earlier version of a shader. vkUpdateDescriptorSets returns nothing; the validation "
         "layer reports a binding past the highest (00315), one of count 0 or one the set layout skips (00316), and a "
         "write into a set layout of no bindings (10009); without the layer nothing reports them, and lavapipe crashed on "
         "the last in 19 of 20 runs on Windows (Lesson 31, Step 3): there, this check is the only report.",
         "Look each write's binding up in the set layout before anything else. A binding with a count of 0 is declared "
         "but holds nothing: writing it is the same mistake (VUID 00316). Past the highest binding, it is VUID 00315; in "
         "a set layout of no bindings at all, 10009.")
{
    const std::vector<DescriptorBinding> layout = {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
                                                   Binding(2u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 0u)};
    const auto past = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER), Write(3u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
    CHECK(Says(past, "binding 3"));
    CHECK(Says(past, "00315"));
    const auto gap = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER), Write(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
    CHECK(Says(gap, "binding 1"));
    CHECK(Says(gap, "00316"));
    const auto empty = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER), Write(2u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
    CHECK(Says(empty, "binding 2"));
    CHECK(Says(empty, "00316"));
    CHECK(Says(ValidateDescriptorWrites({}, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)}), "10009"));   // a set layout of no bindings
}

FRG_TEST("A write of no descriptors is reported",
         "A write must write something: Vulkan requires descriptorCount greater than 0.",
         "Check the write's count before its range; a write of nothing is reported and goes no further.")
{
    const std::vector<DescriptorBinding> layout = {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)};
    const auto problems = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 0u)});
    CHECK(Says(problems, "no descriptors"));
}

FRG_TEST("A type mismatch is reported, naming both types",
         "A buffer written where the set layout has a sampler. The validation layer reports it at vkUpdateDescriptorSets "
         "(VUID 00319); without the layer nothing does, and the shader reads what it reads.",
         "Compare the write's type with the binding's; the message names both, as words.")
{
    const std::vector<DescriptorBinding> layout = {Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)};
    const auto problems = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
    REQUIRE_FALSE(problems.empty());
    CHECK(Says(problems, "binding 0"));
    CHECK(Says(problems, "combined image sampler"));
    CHECK(Says(problems, "uniform buffer"));
    CHECK(Says(problems, "00319"));
    // Another pair, so that the words come from the two types and from nothing else.
    const std::vector<DescriptorBinding> images = {Binding(0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)};
    const auto other = ValidateDescriptorWrites(images, {Write(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE)});
    CHECK(Says(other, "is a storage image in the set layout, and the write a sampled image"));
}

FRG_TEST("A write running past the end of an array binding is reported",
         "An array of four textures written with six entries overruns. With no binding after it, Vulkan's VUID 00321 is "
         "broken; with one, Vulkan would carry the last two into it (Lesson 31, Step 4), and the engine, which writes one "
         "binding per write, reports it all the same.",
         "arrayElement plus count must not exceed the binding's count, added in 64 bits so that a huge element cannot "
         "wrap round to a small sum.")
{
    const std::vector<DescriptorBinding> layout = {
        Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u)};
    const auto past = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 6u)});
    CHECK(Says(past, "runs past"));
    CHECK(Says(past, "00321"));   // no binding after binding 0: Vulkan has nothing to carry the rest into
    // A write past the binding covers nothing beyond it: element 4,294,967,295 of a binding of 4 leaves all 4 unwritten.
    const auto far = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 0xFFFFFFFFu)});
    CHECK(Says(far, "binding 0 is never written"));
    CHECK_FALSE(Says(far, "of its"));
    const std::vector<DescriptorBinding> two = {Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u),
                                                Binding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u)};
    const auto carried = ValidateDescriptorWrites(two, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 6u),
                                                        Write(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u)});
    CHECK(Says(carried, "runs past"));
    CHECK_FALSE(Says(carried, "00321"));   // valid Vulkan, carried into binding 1: the engine's own rule
    const std::vector<DescriptorBinding> skipped = {Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u),
                                                    Binding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0u)};
    CHECK(Says(ValidateDescriptorWrites(skipped, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 6u)}), "00321"));   // count 0: skipped
    // Ten from binding 0 of two bindings of 4: the 6 left over do not fit in binding 1's 4, so Vulkan has nowhere for 2.
    const auto beyond = ValidateDescriptorWrites(two, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 10u)});
    CHECK(Says(beyond, "runs past"));
    CHECK(Says(beyond, "00321"));
    CHECK(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u)}).empty());
    CHECK(Says(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 0xFFFFFFFFu)}), "runs past"));
}

FRG_TEST("Elements of an array left out are reported, unless the binding is partially bound",
         "Elements 2 and 3 of a four-element array, written from element 2, stay within the binding; elements 0 and 1 are "
         "left out. Vulkan requires every element a shader uses to be written before the set is used, unless the binding "
         "is PARTIALLY_BOUND, and a shader that uses the array uses every element.",
         "Element plus count against the binding's count; then, per binding, the elements no write covered: from the "
         "writes' [first, end) ranges, sorted. A PARTIALLY_BOUND binding may leave elements out.")
{
    std::vector<DescriptorBinding> layout = {
        Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u)};
    const auto part = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 2u)});
    CHECK_FALSE(Says(part, "runs past"));
    CHECK(Says(part, "2 of its 4 elements never written, the first at element 0"));
    CHECK(Says(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 3u)}), "runs past"));
    CHECK(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 2u),
                                            Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 0u)}).empty());
    CHECK(Says(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, 0u),
                                                 Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, 3u)}),
               "2 of its 4 elements never written, the first at element 1"));
    // Lesson 31, Step 8's figure: [2, 4) and [6, 8) of 8 leave 0, 1, 4 and 5.
    const std::vector<DescriptorBinding> eight = {Binding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8u)};
    CHECK(Says(ValidateDescriptorWrites(eight, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 2u),
                                                Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 6u)}),
               "binding 0 has 4 of its 8 elements never written, the first at element 0"));
    layout[0].flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    CHECK(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2u, 2u)}).empty());
}

FRG_TEST("Two writes to one binding are reported only where their elements meet",
         "The same element written twice: the second write silently wins, a bug that depends on the order of a loop. "
         "Two writes to different elements of one array are how a bindless table is filled, a slot at a time.",
         "Keep, per binding, the elements each write covered, [first, first + count); a new write that overlaps one is "
         "written twice. Comparing binding numbers alone reports the slot-at-a-time case too.")
{
    const std::vector<DescriptorBinding> one = {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)};
    CHECK(Says(ValidateDescriptorWrites(one, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER), Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)}),
               "written twice"));
    // Three writes of one element: one message for each write after the first, however many earlier writes it meets.
    const auto thrice = ValidateDescriptorWrites(one, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER), Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
                                                       Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
    CHECK(std::count_if(thrice.begin(), thrice.end(), [](const std::string& p) { return p.find("written twice") != std::string::npos; }) == 2);
    const std::vector<DescriptorBinding> array = {Binding(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 8u)};
    CHECK(ValidateDescriptorWrites(array, {Write(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, 0u), Write(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, 1u),
                                           Write(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 6u, 2u)}).empty());
    CHECK(Says(ValidateDescriptorWrites(array, {Write(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4u, 0u), Write(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 2u, 3u)}),
               "written twice"));
}

FRG_TEST("A binding left unwritten is reported",
         "An allocated set holds nothing until it is written; a dispatch whose shader uses a binding never written is "
         "invalid (Lesson 30, Step 4 measured VUID 08114), and what the shader reads there is undefined.",
         "After checking the writes, check that every binding of the set layout was written by one of them.")
{
    const std::vector<DescriptorBinding> layout = {
        Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
        Binding(1u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)};
    const auto problems = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)});
    CHECK(Says(problems, "binding 1 is never written"));
}

FRG_TEST("A binding with no descriptors, or partially bound, need not be written",
         "A binding of count 0 holds nothing to write; a PARTIALLY_BOUND binding (a bindless table, Lesson 42) is "
         "allowed to have descriptors nobody wrote.",
         "Skip bindings whose count is 0 or whose flags have VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT when looking for "
         "bindings never written.")
{
    std::vector<DescriptorBinding> layout = {Binding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
                                             Binding(1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 0u),
                                             Binding(2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1024u)};
    layout[2].flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    CHECK(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)}).empty());
}

FRG_TEST("A binding of immutable samplers is not written, and need not be",
         "A SAMPLER binding with immutable samplers holds them from the moment the set is allocated, and a write to it is "
         "not allowed (VUID 02752): it is one of the two kinds of binding with descriptors that a set's writes may leave "
         "out (the other is PARTIALLY_BOUND).",
         "Report a write to a SAMPLER binding that has immutable samplers, and skip such a binding when looking for "
         "bindings never written. A COMBINED_IMAGE_SAMPLER with immutable samplers still needs its image written.")
{
    std::vector<DescriptorBinding> layout = {Binding(0u, VK_DESCRIPTOR_TYPE_SAMPLER), Binding(1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE),
                                             Binding(2u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)};
    layout[0].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5A})};
    layout[2].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5B})};
    CHECK(ValidateDescriptorWrites(layout, {Write(1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE),
                                            Write(2u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)}).empty());
    CHECK(Says(ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_SAMPLER), Write(1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE),
                                                 Write(2u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)}), "02752"));
    CHECK(Says(ValidateDescriptorWrites(layout, {Write(1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE)}), "binding 2 is never written"));
    const auto asImage = ValidateDescriptorWrites(layout, {Write(0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE), Write(1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE),
                                                           Write(2u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)});
    CHECK(Says(asImage, "00319"));            // the wrong type for binding 0
    CHECK_FALSE(Says(asImage, "02752"));      // 02752 is about writes of type SAMPLER
}

FRG_TEST("An empty set layout with no writes is fine",
         "Degenerate, but it must not report a problem for a set that has nothing in it.",
         "Empty in, empty out.")
{
    CHECK(ValidateDescriptorWrites({}, {}).empty());
}

template <typename W>
constexpr bool CanMakeWritesOn = requires(W&& writer) { std::forward<W>(writer).MakeWrites(VkDescriptorSet{}); };
static_assert(CanMakeWritesOn<DescriptorWriter&>, "a writer you keep can make its writes");
static_assert(!CanMakeWritesOn<DescriptorWriter>, "a temporary writer cannot: the writes would point into it after it is gone");

static VkImageView FakeView(uintptr_t n) { return reinterpret_cast<VkImageView>(n); }

FRG_TEST("Each write lands with its binding, array element, count and data",
         "An image and a buffer as Vulkan reads them: which binding, from which element, how many, of which type, "
         "and pointing at the right infos.",
         "One VkWriteDescriptorSet per write, pointing into the writer's storage at that write's own first info: a second "
         "image or buffer that shows the first's data was pointed at the start of the storage, not at its first.")
{
    const auto set = reinterpret_cast<VkDescriptorSet>(uintptr_t{0x5E7});
    const auto buffer = reinterpret_cast<VkBuffer>(uintptr_t{0xB0});
    DescriptorWriter w;
    w.WriteImage(1u, FakeView(7), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 5u)
     .WriteBuffer(0u, buffer, 64u, 256u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
     .WriteImage(2u, FakeView(8), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
     .WriteBuffer(3u, buffer, 128u, 512u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    const auto writes = w.MakeWrites(set);
    REQUIRE(writes.size() == 4u);
    CHECK(writes[0].dstSet == set);
    CHECK(writes[0].dstBinding == 1u);
    CHECK(writes[0].dstArrayElement == 5u);
    CHECK(writes[0].descriptorCount == 1u);
    CHECK(writes[0].pImageInfo->imageView == FakeView(7));
    CHECK(writes[0].pImageInfo->imageLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    CHECK(writes[1].descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    CHECK(writes[1].pBufferInfo->offset == 64u);
    CHECK(writes[1].pBufferInfo->range == 256u);
    // The second of each kind points at its own info, not at the first's: each write's pointer is its kind's first index.
    CHECK(writes[2].pImageInfo->imageView == FakeView(8));
    CHECK(writes[2].pImageInfo->imageLayout == VK_IMAGE_LAYOUT_GENERAL);
    CHECK(writes[3].pBufferInfo->offset == 128u);
    CHECK(writes[3].pBufferInfo->range == 512u);
}

FRG_TEST("Texel buffers and acceleration structures are written too",
         "A texel buffer view through pTexelBufferView; an acceleration structure — the ray queries of Lessons 125 and 126 read "
         "one — through a chained VkWriteDescriptorSetAccelerationStructureKHR.",
         "The acceleration structure's structure lives in the writer, sized before it is pointed at.")
{
    const auto view = reinterpret_cast<VkBufferView>(uintptr_t{0x7E});
    const auto view2 = reinterpret_cast<VkBufferView>(uintptr_t{0x7F});
    const auto tlas = reinterpret_cast<VkAccelerationStructureKHR>(uintptr_t{0xA5});
    const auto tlas2 = reinterpret_cast<VkAccelerationStructureKHR>(uintptr_t{0xA6});
    DescriptorWriter w;
    w.WriteTexelBuffer(4u, view, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER).WriteAccelerationStructure(5u, tlas).WriteAccelerationStructure(6u, tlas2)
     .WriteTexelBuffer(7u, view2);
    const auto writes = w.MakeWrites(VK_NULL_HANDLE);
    REQUIRE(writes.size() == 4u);
    CHECK(writes[0].pTexelBufferView[0] == view);
    CHECK(writes[1].descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR);
    const auto* a = static_cast<const VkWriteDescriptorSetAccelerationStructureKHR*>(writes[1].pNext);
    const auto* b = static_cast<const VkWriteDescriptorSetAccelerationStructureKHR*>(writes[2].pNext);
    REQUIRE(a != nullptr);
    REQUIRE(b != nullptr);
    CHECK(a->sType == VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR);
    CHECK(a->accelerationStructureCount == 1u);
    CHECK(a->pAccelerationStructures[0] == tlas);
    CHECK(b->pAccelerationStructures[0] == tlas2);
    CHECK(writes[3].pTexelBufferView[0] == view2);   // the second texel buffer's own view
}

FRG_TEST("WriteBuffers writes several buffers with one write",
         "An array binding is written in one go: one VkWriteDescriptorSet, descriptorCount of them.",
         "Two writes, or a count of 1, mean WriteBuffers wrote element by element or lost the span's length.")
{
    const VkBuffer a = reinterpret_cast<VkBuffer>(uintptr_t(0x100)), b = reinterpret_cast<VkBuffer>(uintptr_t(0x200));
    const VkDescriptorBufferInfo infos[2] = {{a, 0u, 64u}, {b, 0u, 64u}};
    DescriptorWriter w;
    w.WriteBuffers(3u, std::span<const VkDescriptorBufferInfo>(infos), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    const auto writes = w.MakeWrites(VK_NULL_HANDLE);
    REQUIRE(writes.size() == 1u);
    CHECK(writes[0].dstBinding == 3u);
    CHECK(writes[0].descriptorCount == 2u);
    CHECK(writes[0].pBufferInfo[1].buffer == b);
}

FRG_TEST("A whole array of images is one write, from its first element",
         "Filling a bindless table: many descriptors in one write, starting wherever the free slots start.",
         "WriteImages copies the infos in order; the write's count is their number.")
{
    const VkDescriptorImageInfo images[] = {{VK_NULL_HANDLE, FakeView(1), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                            {VK_NULL_HANDLE, FakeView(2), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                            {VK_NULL_HANDLE, FakeView(3), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
    DescriptorWriter w;
    w.WriteImages(2u, images, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100u);
    const auto writes = w.MakeWrites(VK_NULL_HANDLE);
    REQUIRE(writes.size() == 1u);
    CHECK(writes[0].dstArrayElement == 100u);
    CHECK(writes[0].descriptorCount == 3u);
    CHECK(writes[0].pImageInfo[2].imageView == FakeView(3));
    // A bindless table: 4096 slots, partially bound, so the 4093 not written are allowed.
    std::vector<DescriptorBinding> layout{DescriptorBinding{2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4096u, VK_SHADER_STAGE_FRAGMENT_BIT}};
    layout[0].flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    CHECK(ValidateDescriptorWrites(layout, w.Planned()).empty());
    // What the check is given: PlannedWrite is binding, type, count, element, in that order.
    const auto planned = w.Planned();
    REQUIRE(planned.size() == 1u);
    CHECK(planned[0].binding == 2u);
    CHECK(planned[0].type == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
    CHECK(planned[0].count == 3u);
    CHECK(planned[0].arrayElement == 100u);
}

FRG_TEST("Reset forgets every write",
         "One writer, many sets: after Reset nothing of the last set's writes is left to apply to the next.",
         "Clear every storage vector.")
{
    DescriptorWriter w;
    w.WriteImage(0u, FakeView(1), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE).WriteTexelBuffer(1u, VK_NULL_HANDLE);
    w.Reset();
    CHECK(w.MakeWrites(VK_NULL_HANDLE).empty());
    CHECK(w.Planned().empty());
}

// ------------------------------------------------------------------ writes on the GPU, judged by what the shader reads

FRG_TEST("WriteBuffer points the shader at the buffer",
         "A set is empty until it is written: the shader reads whatever the binding points at, and an unwritten binding "
         "is invalid Vulkan the moment a dispatch uses it.",
         "A validation error at the dispatch naming an unwritten descriptor means Update never reached "
         "vkUpdateDescriptorSets, or wrote another binding. Nothing filled means the buffer, offset or range differ from "
         "those given.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        REQUIRE((layout && sets));
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        Buffer out = FRG::Test::MakeBuffer(*kit, 256u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        std::memset(out.MappedData(), 0, 256u * 4u);
        DescriptorWriter().WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_fill_comp, layout->Handle());
        compute.Dispatch(*kit, *set, 4u);
        const auto v = FRG::Test::Words(out, 256u);
        bool ok = true;
        for (uint32_t i = 0; i < 256u; ++i) ok = ok && v[i] == i * 7u + 1u;
        CHECK_MESSAGE(ok, "the shader did not fill the buffer the set was written to point at");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A sampler filters as its settings say: nearest picks a texel, linear blends two",
         "Filtering is the difference between crisp pixel art and a smooth photograph - and a sampler whose settings never "
         "reached Vulkan looks almost right, which is the hardest kind of wrong to see.",
         "1.0 where 0.5 was expected means linear filtering never reached the sampler (or the other way round): the filter "
         "goes into magFilter and minFilter. A validation error at the dispatch or the submission means WriteImage gave the wrong layout, "
         "or the view or sampler of another binding.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        // A 2 x 1 texture: black, then white. Sampled at the coordinate 0.5 across - exactly between the two texel centres.
        auto texture = ImageBuilder().SetExtent(2u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                           .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(kit->gpu.device, *kit->allocator);
        REQUIRE(texture);
        Buffer staging = FRG::Test::MakeBuffer(*kit, 8u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        const uint32_t texels[2] = {0xFF000000u, 0xFFFFFFFFu};
        std::memcpy(staging.MappedData(), texels, 8u);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, texture->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkBufferImageCopy c{};
            c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            c.imageExtent = {2u, 1u, 1u};
            vkCmdCopyBufferToImage(cb, staging.Handle(), texture->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &c);
            TransitionImage(cb, texture->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        REQUIRE((layout && sets));
        const FRG::Test::RawCompute compute(kit->gpu.device.Handle(), FRG::Test::k_sample_comp, layout->Handle());
        auto sampleWith = [&](Filter filter) {
            auto sampler = SamplerBuilder().SetFilter(filter).SetAddressMode(AddressMode::ClampToEdge).Build(kit->gpu.device);
            REQUIRE(sampler);
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            Buffer out = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            DescriptorWriter()
                .WriteImage(0u, texture->View(), sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
            compute.Dispatch(*kit, *set, 1u);
            float v = -1.f;
            std::memcpy(&v, out.MappedData(), 4u);
            return v;
        };
        const float nearest = sampleWith(Filter::Nearest), linear = sampleWith(Filter::Linear);
        CHECK_MESSAGE((nearest == 0.f || nearest == 1.f), "nearest filtering gave " << nearest << ", not one texel's value");
        CHECK_MESSAGE(std::abs(linear - 0.5f) < 0.01f, "linear filtering gave " << linear << ", not the blend of black and white, 0.5");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
