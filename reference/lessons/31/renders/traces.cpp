// Lesson 31's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 31 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Descriptors/DescriptorSetLayout.cpp), which is linked first, so the
// answer's definitions are what runs. The byhand_ traces check the By-hand answers and the further cases.
// The GPU trace (Step 13) runs on this machine's lavapipe (llvmpipe, Vulkan 1.4.318) with validation layer 1.4.357,
// through the framework's own Instance, Device, MemoryAllocator and CommandPool, made as the tests' MakeKit makes them,
// and under a messenger that answers VK_TRUE, as the tests' StopReportedCalls does: a reported call stops in the layer.
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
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
#include <span>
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

static bool Has(const std::vector<std::string>& m, const char* text)
{
    return std::any_of(m.begin(), m.end(), [&](const std::string& s) { return s.find(text) != std::string::npos; });
}
static size_t CountOf(const std::vector<std::string>& m, const char* text)
{
    return static_cast<size_t>(std::count_if(m.begin(), m.end(), [&](const std::string& s) { return s.find(text) != std::string::npos; }));
}
static bool Is(const std::vector<std::string>& m, std::initializer_list<const char*> exactly)
{
    if (m.size() != exactly.size()) return false;
    size_t i = 0;
    for (const char* e : exactly) if (m[i++] != e) return false;
    return true;
}
static DescriptorBinding B(uint32_t n, VkDescriptorType t, uint32_t count = 1u)
{
    return DescriptorBinding{n, t, count, VK_SHADER_STAGE_COMPUTE_BIT};
}
static PlannedWrite W(uint32_t n, VkDescriptorType t, uint32_t count = 1u, uint32_t element = 0u)
{
    return PlannedWrite{n, t, count, element};
}
constexpr VkDescriptorType UB = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, CIS = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                           SI = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, SAMP = VK_DESCRIPTOR_TYPE_SAMPLER;
static const char* const kNever0 = "binding 0 is never written: a dispatch or draw whose shader uses it is invalid "
                                   "(VUID-vkCmdDispatch-None-08114, for a dispatch)";

// =====================================================================================================================
// Step 10: the check, the trace on the page
TRACE(step10)
{
    std::vector<DescriptorBinding> layout{
        {0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT},   // binding 0: one uniform buffer
        {1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4u, VK_SHADER_STAGE_COMPUTE_BIT}};   // binding 1: an array of 4 images
    std::vector<PlannedWrite> writes{
        {0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, 0u},      // binding 0: 1 descriptor, from element 0
        {1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 2u, 2u}};      // binding 1: 2 descriptors, from element 2
    std::vector<std::string> problems = ValidateDescriptorWrites(layout, writes);
        // problems: one message, "binding 1 has 2 of its 4 elements never written, the first at element 0: a shader
        // that uses the array uses them all, unless the binding is PARTIALLY_BOUND"
    CHECK(Is(problems, {"binding 1 has 2 of its 4 elements never written, the first at element 0: a shader that uses the "
                        "array uses them all, unless the binding is PARTIALLY_BOUND"}));
    writes.push_back({1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 2u, 0u});    // binding 1: elements 0 and 1 as well
    problems = ValidateDescriptorWrites(layout, writes);                 // problems: empty
    CHECK(problems.empty());
    WRONG("walk_unsorted", problems.size() == 1u && problems[0].rfind("binding 1 has 2 of its 4 elements never written, the first at element 0", 0) == 0);
}

// Step 10, the first table: bindings that are not there, and a write of nothing
TRACE(byhand_step10_missing)
{
    const std::vector<DescriptorBinding> layout{B(0u, UB), B(2u, UB, 0u)};   // binding 2 declared with count 0, the highest
    const auto past = ValidateDescriptorWrites(layout, {W(0u, UB), W(3u, UB)});
    CHECK(Is(past, {"a write to binding 3, which the set layout does not declare (VUID-VkWriteDescriptorSet-dstBinding-00315)"}));
    const auto gap = ValidateDescriptorWrites(layout, {W(0u, UB), W(1u, UB)});
    CHECK(Is(gap, {"a write to binding 1, which the set layout does not declare (VUID-VkWriteDescriptorSet-dstBinding-00316)"}));
    const auto zero = ValidateDescriptorWrites(layout, {W(0u, UB), W(2u, UB)});
    CHECK(Is(zero, {"a write to binding 2, which the set layout does not declare with any descriptors "
                    "(VUID-VkWriteDescriptorSet-dstBinding-00316)"}));
    // By hand: the highest worked out without the bindings of count 0 (binding 0 is then the highest): 00315 for binding 2
    WRONG("highest_skips_count0", Has(zero, "00315") && !Has(zero, "00316"));
    // By hand: a binding of count 0 taken as declared: no "does not declare", and the write runs past its 0
    WRONG("count0_declared", !Has(zero, "does not declare") &&
                             Is(zero, {"the write of elements 0 to 0 of binding 2 runs past its 0: one write, one binding "
                                       "(VUID-VkWriteDescriptorSet-dstArrayElement-00321)"}));
    const auto none = ValidateDescriptorWrites({}, {W(0u, UB)});
    CHECK(Is(none, {"a write to binding 0, which the set layout does not declare (VUID-VkWriteDescriptorSet-dstBinding-10009)"}));
    const auto nothing = ValidateDescriptorWrites({B(0u, UB)}, {W(0u, UB, 0u)});
    CHECK(Is(nothing, {"a write to binding 0 of no descriptors (VUID-VkWriteDescriptorSet-descriptorCount-arraylength)", kNever0}));
}

// Step 10, the second table: types, and immutable samplers
TRACE(byhand_step10_types)
{
    CHECK(Is(ValidateDescriptorWrites({B(0u, CIS)}, {W(0u, UB)}),
             {"binding 0 is a combined image sampler in the set layout, and the write a uniform buffer "
              "(VUID-VkWriteDescriptorSet-descriptorType-00319)"}));
    CHECK(Is(ValidateDescriptorWrites({B(0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)}, {W(0u, SI)}),
             {"binding 0 is a storage image in the set layout, and the write a sampled image "
              "(VUID-VkWriteDescriptorSet-descriptorType-00319)"}));
    std::vector<DescriptorBinding> fixed{B(0u, SAMP), B(1u, SI), B(2u, CIS)};
    fixed[0].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5A})};
    fixed[2].immutableSamplers = {reinterpret_cast<VkSampler>(uintptr_t{0x5B})};
    CHECK(Is(ValidateDescriptorWrites(fixed, {W(0u, SAMP), W(1u, SI), W(2u, CIS)}),
             {"binding 0 has immutable samplers, which a write may not replace (VUID-VkWriteDescriptorSet-descriptorType-02752)"}));
    CHECK(Is(ValidateDescriptorWrites(fixed, {W(0u, SI), W(1u, SI), W(2u, CIS)}),
             {"binding 0 is a sampler in the set layout, and the write a sampled image (VUID-VkWriteDescriptorSet-descriptorType-00319)"}));
    CHECK(ValidateDescriptorWrites(fixed, {W(1u, SI), W(2u, CIS)}).empty());
    CHECK(Is(ValidateDescriptorWrites(fixed, {W(1u, SI)}),
             {"binding 2 is never written: a dispatch or draw whose shader uses it is invalid (VUID-vkCmdDispatch-None-08114, for a dispatch)"}));
}

// Step 10, the third table: ranges past a binding, and elements written twice
TRACE(byhand_step10_ranges)
{
    const std::vector<DescriptorBinding> four{B(0u, CIS, 4u)}, two{B(0u, CIS, 4u), B(1u, CIS, 4u)},
                                         skip{B(0u, CIS, 4u), B(1u, CIS, 0u)};
    CHECK(Is(ValidateDescriptorWrites(four, {W(0u, CIS, 6u)}),
             {"the write of elements 0 to 5 of binding 0 runs past its 4: one write, one binding (VUID-VkWriteDescriptorSet-dstArrayElement-00321)"}));
    CHECK(Is(ValidateDescriptorWrites(two, {W(0u, CIS, 6u), W(1u, CIS, 4u)}),
             {"the write of elements 0 to 5 of binding 0 runs past its 4: one write, one binding (Vulkan would carry the rest "
              "into the bindings after it, if they match)"}));
    CHECK(Is(ValidateDescriptorWrites(skip, {W(0u, CIS, 6u)}),
             {"the write of elements 0 to 5 of binding 0 runs past its 4: one write, one binding (VUID-VkWriteDescriptorSet-dstArrayElement-00321)"}));
    const auto ten = ValidateDescriptorWrites(two, {W(0u, CIS, 10u)});
    CHECK(Is(ten, {"the write of elements 0 to 9 of binding 0 runs past its 4: one write, one binding (VUID-VkWriteDescriptorSet-dstArrayElement-00321)",
                   "binding 1 is never written: a dispatch or draw whose shader uses it is invalid (VUID-vkCmdDispatch-None-08114, for a dispatch)"}));
    // By hand: "any binding after counts as room": ten into two bindings of 4 would be "carried"
    WRONG("room_any_binding", Has(ten, "Vulkan would carry") && !Has(ten, "00321"));
    const auto far = ValidateDescriptorWrites(four, {W(0u, CIS, 2u, 0xFFFFFFFFu)});
    CHECK(Is(far, {"the write of elements 4294967295 to 4294967296 of binding 0 runs past its 4: one write, one binding "
                   "(VUID-VkWriteDescriptorSet-dstArrayElement-00321)", kNever0}));
    CHECK(0xFFFFFFFFu + 2u == 1u);                         // in 32 bits the end wraps round to 1
    // By hand: the end summed in 32 bits: 1, not past 4: no "runs past"; the walk counts 0-3 before the range, its end 1
    // moves the mark to 1, and 1-3 are counted again: 7 of 4
    WRONG("end_in_32_bits", Is(far, {"binding 0 has 7 of its 4 elements never written, the first at element 0: a shader "
                                     "that uses the array uses them all, unless the binding is PARTIALLY_BOUND"}));
    // By hand: a gap counted past the binding's count: 4294967295 of its 4
    WRONG("walk_uncapped", Has(far, "runs past") &&
                           Has(far, "binding 0 has 4294967295 of its 4 elements never written, the first at element 0"));
    CHECK(ValidateDescriptorWrites(four, {W(0u, CIS, 4u)}).empty());                       // fills it exactly: not past
    CHECK(!Has(ValidateDescriptorWrites(four, {W(0u, CIS, 2u, 2u)}), "runs past"));          // elements 2 and 3 of 4
    // written twice
    const std::vector<DescriptorBinding> one{B(0u, UB)}, eight{B(0u, SI, 8u)};
    CHECK(Is(ValidateDescriptorWrites(one, {W(0u, UB), W(0u, UB)}), {"binding 0 has elements written twice: the second write wins"}));
    const auto thrice = ValidateDescriptorWrites(one, {W(0u, UB), W(0u, UB), W(0u, UB)});
    CHECK(CountOf(thrice, "written twice") == 2u && thrice.size() == 2u);
    // By hand: no break: the third write meets two earlier ones, one message each: 3 in all
    WRONG("overlap_no_break", CountOf(thrice, "written twice") == 3u);
    const auto slots = ValidateDescriptorWrites(eight, {W(0u, SI, 1u, 0u), W(0u, SI, 1u, 1u), W(0u, SI, 6u, 2u)});
    CHECK(slots.empty());
    // By hand: two writes to one binding meet whatever their elements: 2 messages for three writes that do not meet
    WRONG("overlap_by_binding", CountOf(slots, "written twice") == 2u && slots.size() == 2u);
    CHECK(Is(ValidateDescriptorWrites(eight, {W(0u, SI, 4u, 0u), W(0u, SI, 2u, 3u)}),
             {"binding 0 has elements written twice: the second write wins",
              "binding 0 has 3 of its 8 elements never written, the first at element 5: a shader that uses the array uses "
              "them all, unless the binding is PARTIALLY_BOUND"}));
}

// Step 10, the fourth table: the walk
TRACE(byhand_step10_walk)
{
    std::vector<DescriptorBinding> four{B(0u, CIS, 4u)};
    const auto later = ValidateDescriptorWrites(four, {W(0u, CIS, 2u, 2u), W(0u, CIS, 2u, 0u)});
    CHECK(later.empty());
    // By hand: walked in the order written, [2, 4) first, the gap before it is counted
    WRONG("walk_unsorted", Is(later, {"binding 0 has 2 of its 4 elements never written, the first at element 0: a shader that "
                                      "uses the array uses them all, unless the binding is PARTIALLY_BOUND"}));
    CHECK(Is(ValidateDescriptorWrites(four, {W(0u, CIS, 1u, 0u), W(0u, CIS, 1u, 3u)}),
             {"binding 0 has 2 of its 4 elements never written, the first at element 1: a shader that uses the array uses "
              "them all, unless the binding is PARTIALLY_BOUND"}));
    CHECK(Is(ValidateDescriptorWrites({B(0u, CIS, 8u)}, {W(0u, CIS, 2u, 2u), W(0u, CIS, 2u, 6u)}),
             {"binding 0 has 4 of its 8 elements never written, the first at element 0: a shader that uses the array uses "
              "them all, unless the binding is PARTIALLY_BOUND"}));
    CHECK(Is(ValidateDescriptorWrites({B(0u, UB), B(1u, CIS)}, {W(0u, UB)}),
             {"binding 1 is never written: a dispatch or draw whose shader uses it is invalid (VUID-vkCmdDispatch-None-08114, for a dispatch)"}));
    four[0].flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    const auto partly = ValidateDescriptorWrites(four, {W(0u, CIS, 2u, 2u)});
    CHECK(partly.empty());
    // By hand: a PARTIALLY_BOUND binding walked like any other
    WRONG("walk_partially_bound", Has(partly, "2 of its 4 elements never written"));
    std::vector<DescriptorBinding> table{B(0u, UB), B(1u, SI, 0u), B(2u, SI, 1024u)};
    table[2].flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    CHECK(ValidateDescriptorWrites(table, {W(0u, UB)}).empty());
    CHECK(ValidateDescriptorWrites({}, {}).empty());
    CHECK(ValidateDescriptorWrites({B(0u, UB), B(1u, CIS)}, {W(0u, UB), W(1u, CIS)}).empty());
}

// =====================================================================================================================
// Step 11: the writes as Vulkan reads them, the trace on the page
TRACE(step11)
{
    VkBuffer buffer = reinterpret_cast<VkBuffer>(uintptr_t{0xB0});          // a made-up handle: nothing here calls Vulkan
    VkImageView view = reinterpret_cast<VkImageView>(uintptr_t{0x7});       // made up too
    VkDescriptorSet set = reinterpret_cast<VkDescriptorSet>(uintptr_t{0x5E7});    // and the set
    DescriptorWriter writer;                                                // writer: no writes
    CHECK(writer.Planned().empty());
    writer.WriteBuffer(0u, buffer, 64u, 256u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);   // writer: 1 write, to binding 0
    CHECK(writer.Planned().size() == 1u && writer.Planned()[0].binding == 0u);
    writer.WriteImage(1u, view, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
                                                                            // writer: 2 writes; the second to binding 1
    CHECK(writer.Planned().size() == 2u && writer.Planned()[1].binding == 1u);
    writer.WriteBuffer(2u, buffer, 128u, 512u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);  // writer: 3 writes
    CHECK(writer.Planned().size() == 3u);
    std::vector<VkWriteDescriptorSet> writes = writer.MakeWrites(set);
        // writes[0]: binding 0, element 0, count 1, STORAGE_BUFFER; pBufferInfo: buffer, offset 64, range 256
        // writes[1]: binding 1, STORAGE_IMAGE; pImageInfo: view, layout GENERAL
        // writes[2]: binding 2; pBufferInfo: offset 128, range 512, its own info; every dstSet is set
    if (writes.size() != 3u) { CHECK(false); return; }                                       //~
    CHECK(writes[0].sType == VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET && writes[0].dstSet == set);
    CHECK(writes[0].dstBinding == 0u && writes[0].dstArrayElement == 0u && writes[0].descriptorCount == 1u);
    CHECK(writes[0].descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    CHECK(writes[0].pBufferInfo->buffer == buffer && writes[0].pBufferInfo->offset == 64u && writes[0].pBufferInfo->range == 256u);
    CHECK(writes[1].dstSet == set && writes[1].dstBinding == 1u && writes[1].descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    CHECK(writes[1].pImageInfo->imageView == view && writes[1].pImageInfo->imageLayout == VK_IMAGE_LAYOUT_GENERAL);
    CHECK(writes[2].dstSet == set && writes[2].dstBinding == 2u);
    CHECK(writes[2].pBufferInfo->offset == 128u && writes[2].pBufferInfo->range == 512u);
    // By hand: without + first, writes[2] shows writes[0]'s info   //~
    WRONG("buffer_ignores_first", writes[2].pBufferInfo->offset == 64u && writes[2].pBufferInfo->range == 256u);
    // By hand: first taken after the copy: writes[0] shows the next buffer write's info (writes[2]'s points past the end)   //~
    WRONG("first_after_copy", writes[0].pBufferInfo->offset == 128u && writes[0].pBufferInfo->range == 512u &&
                              writes[2].pBufferInfo == writes[0].pBufferInfo + 1);   // one past the end: compared, not read
}

// Step 11's further cases
TRACE(byhand_step11)
{
    const VkBuffer a = reinterpret_cast<VkBuffer>(uintptr_t{0x100}), b = reinterpret_cast<VkBuffer>(uintptr_t{0x200});
    const VkDescriptorBufferInfo infos[2] = {{a, 0u, 64u}, {b, 0u, 64u}};
    DescriptorWriter w1;
    w1.WriteBuffers(3u, infos, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    const auto one = w1.MakeWrites(VK_NULL_HANDLE);
    CHECK(one.size() == 1u && one[0].dstBinding == 3u && one[0].descriptorCount == 2u && one[0].pBufferInfo[1].buffer == b);
    const auto V = [](uintptr_t n) { return reinterpret_cast<VkImageView>(n); };
    const VkDescriptorImageInfo images[3] = {{VK_NULL_HANDLE, V(1), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                             {VK_NULL_HANDLE, V(2), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                             {VK_NULL_HANDLE, V(3), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
    DescriptorWriter w2;
    w2.WriteImages(2u, images, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100u);
    const auto arr = w2.MakeWrites(VK_NULL_HANDLE);
    CHECK(arr.size() == 1u && arr[0].dstArrayElement == 100u && arr[0].descriptorCount == 3u && arr[0].pImageInfo[2].imageView == V(3));
    // By hand: WriteImages with a count of 1 whatever the span holds
    WRONG("images_count_1", arr.size() == 1u && arr[0].descriptorCount == 1u);
    const auto view = reinterpret_cast<VkBufferView>(uintptr_t{0x7E}), view2 = reinterpret_cast<VkBufferView>(uintptr_t{0x7F});
    const auto tlas = reinterpret_cast<VkAccelerationStructureKHR>(uintptr_t{0xA5});
    const auto tlas2 = reinterpret_cast<VkAccelerationStructureKHR>(uintptr_t{0xA6});
    DescriptorWriter w3;
    w3.WriteTexelBuffer(4u, view, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER).WriteAccelerationStructure(5u, tlas)
      .WriteAccelerationStructure(6u, tlas2).WriteTexelBuffer(7u, view2);
    const auto ws = w3.MakeWrites(VK_NULL_HANDLE);
    if (ws.size() != 4u) { CHECK(false); return; }
    CHECK(ws[0].pTexelBufferView[0] == view && ws[0].descriptorType == VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER);
    CHECK(ws[3].pTexelBufferView[0] == view2 && ws[3].descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER);
    for (const VkWriteDescriptorSet& as : {ws[1], ws[2]})
        CHECK(as.descriptorType == VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR && as.descriptorCount == 1u &&
              as.pImageInfo == nullptr && as.pBufferInfo == nullptr && as.pTexelBufferView == nullptr);
    const auto* s1 = static_cast<const VkWriteDescriptorSetAccelerationStructureKHR*>(ws[1].pNext);
    const auto* s2 = static_cast<const VkWriteDescriptorSetAccelerationStructureKHR*>(ws[2].pNext);
    CHECK(s1 && s2 && s1 != s2);
    if (!s1 || !s2) return;
    for (const auto* s : {s1, s2})
        CHECK(s->sType == VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR && s->accelerationStructureCount == 1u);
    CHECK(s1->pAccelerationStructures[0] == tlas && s2->pAccelerationStructures[0] == tlas2);
    // By hand: without + first, the second texel buffer shows the first's view
    WRONG("texel_ignores_first", ws[3].pTexelBufferView[0] == view);
    // By hand: one structure for every acceleration structure: both writes point at it, and it names the last, tlas2
    WRONG("one_structure", s1 == s2 && s1->pAccelerationStructures[0] == tlas2);
    DescriptorWriter w4;
    w4.WriteImage(0u, V(9), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    const auto def = w4.MakeWrites(VK_NULL_HANDLE);
    CHECK(def.size() == 1u && def[0].descriptorType == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER && def[0].dstArrayElement == 0u);
    // A vector that grows moves: a pointer to element 0 taken before the second push_back no longer points into it
    std::vector<VkDescriptorBufferInfo> grow;
    grow.push_back({a, 0u, 64u});
    const VkDescriptorBufferInfo* before = grow.data();
    CHECK(grow.capacity() == 1u);
    grow.push_back({b, 0u, 64u});
    CHECK(grow.data() != before);
}

// =====================================================================================================================
// Step 12: Planned and Reset, the trace on the page
TRACE(step12)
{
    const auto V = [](uintptr_t n) { return reinterpret_cast<VkImageView>(n); };                                   //~
    const VkDescriptorImageInfo images[3] = {{VK_NULL_HANDLE, V(1), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},      //~
                                             {VK_NULL_HANDLE, V(2), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},      //~
                                             {VK_NULL_HANDLE, V(3), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};     //~
    DescriptorWriter writer;
    writer.WriteImages(2u, images, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100u);   // writer: 1 write, 3 images from element 100
    std::vector<PlannedWrite> planned = writer.Planned();
        // planned: one PlannedWrite, {binding 2, SAMPLED_IMAGE, count 3, element 100}
    CHECK(planned.size() == 1u);
    if (planned.size() != 1u) return;                                                                          //~
    CHECK(planned[0].binding == 2u && planned[0].type == VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE);
    CHECK(planned[0].count == 3u && planned[0].arrayElement == 100u);
    // By hand: built in PendingWrite's order, count and element trade places   //~
    WRONG("planned_swapped", planned.size() == 1u && planned[0].count == 100u && planned[0].arrayElement == 3u);
    writer.Reset();                                       // writer: no writes
    std::vector<PlannedWrite> after = writer.Planned();   // after: empty
    CHECK(after.empty() && writer.MakeWrites(VK_NULL_HANDLE).empty());
    // By hand: a Reset that keeps the writes   //~
    WRONG("reset_keeps_writes", after.size() == 1u);
}

// Step 12's further case: the planned writes checked against a bindless table of 4,096, PARTIALLY_BOUND
TRACE(byhand_step12)
{
    const auto V = [](uintptr_t n) { return reinterpret_cast<VkImageView>(n); };
    const VkDescriptorImageInfo images[3] = {{VK_NULL_HANDLE, V(1), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                             {VK_NULL_HANDLE, V(2), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                             {VK_NULL_HANDLE, V(3), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
    DescriptorWriter writer;
    writer.WriteImages(2u, images, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 100u);
    std::vector<DescriptorBinding> table{DescriptorBinding{2u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 4096u, VK_SHADER_STAGE_FRAGMENT_BIT}};
    table[0].flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
    const auto checked = ValidateDescriptorWrites(table, writer.Planned());
    CHECK(checked.empty());
    // By hand: count and element swapped: 100 descriptors from element 3, inside 4,096, so the check still says nothing
    WRONG("planned_swapped", checked.empty());
    table[0].flags = 0u;
    CHECK(Is(ValidateDescriptorWrites(table, writer.Planned()),
             {"binding 2 has 4093 of its 4096 elements never written, the first at element 0: a shader that uses the array "
              "uses them all, unless the binding is PARTIALLY_BOUND"}));
}

// =====================================================================================================================
// Step 13: the update, on the course's GPU
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant()) std::printf("  report: %s\n", g_reports.back().c_str());
    return VK_TRUE;
}
static bool Reported(const char* id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}
struct Kit
{
    Instance instance;
    Device   device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    VkDebugUtilsMessengerEXT       keep{VK_NULL_HANDLE};
    ~Kit()
    {
        pool.reset();
        allocator.reset();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
static std::unique_ptr<Kit> MakeKit()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 31 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt, std::nullopt});
    kit->allocator.emplace(AllocatorBuilder().Build(kit->device).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->device.GraphicsQueue().FamilyIndex();
    kit->pool.emplace(CommandPool::Create(kit->device, desc).Value());
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->keep);
    g_reports.clear();
    return kit;
}
// fill.comp (Lesson 30's test shader) through `set`, as the tests' RawCompute dispatches it: 4 groups of 64, then a
// barrier so that the host reads what the shader wrote. Its pipeline is made by hand: FRG's compute pipelines are Lesson 55's.
static const char* kFillComp =
    "#version 450\n"
    "layout(local_size_x = 64) in;\n"
    "layout(set = 0, binding = 0) buffer Out { uint v[]; } outBuf;\n"
    "void main() { const uint i = gl_GlobalInvocationID.x; outBuf.v[i] = i * 7u + 1u; }\n";
static void Dispatch(Kit& kit, const char* glsl, VkDescriptorSetLayout setLayout, VkDescriptorSet set, uint32_t groups)
{
    const VkDevice d = kit.device.Handle();
    auto code = CompileGlsl(glsl, ShaderStage::Compute, "trace.comp");
    if (!code) { std::printf("no SPIR-V: %s\n", code.GetError().Detail().c_str()); std::exit(2); }
    VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    smi.codeSize = code->spirv.size() * 4u; smi.pCode = code->spirv.data();
    VkShaderModule module = VK_NULL_HANDLE;
    vkCreateShaderModule(d, &smi, nullptr, &module);
    VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    li.setLayoutCount = 1u; li.pSetLayouts = &setLayout;
    VkPipelineLayout pl = VK_NULL_HANDLE;
    vkCreatePipelineLayout(d, &li, nullptr, &pl);
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.layout = pl;
    ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    ci.stage.module = module; ci.stage.pName = "main";
    VkPipeline pipeline = VK_NULL_HANDLE;
    vkCreateComputePipelines(d, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
    vkDestroyShaderModule(d, module, nullptr);
    auto ran = ImmediateSubmit(kit.device, *kit.pool, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, groups, 1u, 1u);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
    });
    (void)ran;
    vkDestroyPipeline(d, pipeline, nullptr);
    vkDestroyPipelineLayout(d, pl, nullptr);
}
static bool Filled(const Buffer& b, uint32_t words)
{
    std::vector<uint32_t> v(words);
    std::memcpy(v.data(), b.MappedData(), words * 4u);
    for (uint32_t i = 0; i < words; ++i) if (v[i] != i * 7u + 1u) return false;
    return true;
}

// A wrong version of Steps 10 to 12 may hand Vulkan an info past its storage: the GPU traces run only for the answer
// and for the one wrong version they are about.
static bool SkipGpu() { return *::trace::Variant() && std::strcmp(::trace::Variant(), "update_first_only") != 0; }

TRACE(step13)
{
    if (SkipGpu()) return;                                                                                                     //~
    auto kit = MakeKit();                                                                                                     //~
    const Device& device = kit->device;                                                                                        //~
    auto setLayout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);   //~
    auto sets = DescriptorAllocator::Create(device);                                                                           //~
    if (!setLayout || !sets) { CHECK(false); return; }                                                                         //~
    auto set = sets->Allocate(*setLayout);                                                                                     //~
    if (!set) { CHECK(false); return; }                                                                                        //~
    Buffer out = BufferBuilder().SetSize(1024u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostCached).Build(device, *kit->allocator).Value();   //~
    std::memset(out.MappedData(), 0, 1024u);                                                                                   //~
    DescriptorWriter writer;
    writer.WriteBuffer(0u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);   // writer: 1 write
    writer.Update(device, *set);           // set: binding 0 points at out, all of it; fill.comp, dispatched through set, fills out
    Dispatch(*kit, kFillComp, setLayout->Handle(), *set, 4u);                                                                  //~
    CHECK(Filled(out, 256u));
    CHECK(g_reports.empty());
}

// Step 13's By-hand: an Update that gives Vulkan only the first write. Two bindings written by one writer; the shader
// reads binding 1 too. With only the first write applied, binding 1 is never written: the layer reports 08114 at the
// dispatch (under a messenger that answers VK_TRUE, as in the tests: the dispatch is stopped), and nothing is filled.
static const char* kFillBoth =
    "#version 450\n"
    "layout(local_size_x = 64) in;\n"
    "layout(set = 0, binding = 0) buffer A { uint v[]; } a;\n"
    "layout(set = 0, binding = 1) buffer B { uint v[]; } b;\n"
    "void main() { const uint i = gl_GlobalInvocationID.x; a.v[i] = i * 7u + 1u; b.v[i] = i * 7u + 1u; }\n";
TRACE(byhand_step13)
{
    if (SkipGpu()) return;
    auto kit = MakeKit();
    const Device& device = kit->device;
    auto setLayout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                         .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    auto sets = DescriptorAllocator::Create(device);
    if (!setLayout || !sets) { CHECK(false); return; }
    auto set = sets->Allocate(*setLayout);
    if (!set) { CHECK(false); return; }
    Buffer a = BufferBuilder().SetSize(1024u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostCached).Build(device, *kit->allocator).Value();
    Buffer b = BufferBuilder().SetSize(1024u).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostCached).Build(device, *kit->allocator).Value();
    std::memset(a.MappedData(), 0, 1024u);
    std::memset(b.MappedData(), 0, 1024u);
    DescriptorWriter writer;
    writer.WriteBuffer(0u, a.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
          .WriteBuffer(1u, b.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
    writer.Update(device, *set);
    Dispatch(*kit, kFillBoth, setLayout->Handle(), *set, 4u);
    CHECK(Filled(a, 256u) && Filled(b, 256u) && g_reports.empty());
    WRONG("update_first_only", Reported("VUID-vkCmdDispatch-None-08114") && !Filled(a, 256u) && !Filled(b, 256u));
}
