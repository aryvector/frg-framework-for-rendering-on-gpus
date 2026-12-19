// Lesson 78's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 78 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Descriptors/Robustness.cpp), which is linked first, so the answer's
// definitions are what runs.
// Step 7's trace runs on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance and Device. The others need no GPU.
#include <Core/Result.hpp>
#include <Descriptors/Robustness.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Descriptors;

namespace
{
using Problems = std::vector<std::string>;
bool Starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
bool Ends(const std::string& s, const char* e)
{
    const size_t n = std::strlen(e);
    return s.size() >= n && s.compare(s.size() - n, n, e) == 0;
}
bool Has(const std::string& s, const char* t) { return s.find(t) != std::string::npos; }
const char* const V02998 = "(VUID-VkDescriptorBufferInfo-buffer-02998)";
const char* const V02999 = "(VUID-VkDescriptorBufferInfo-buffer-02999)";
const char* const V02997 = "(VUID-VkWriteDescriptorSet-descriptorType-02997)";
const char* const V07683 = "(VUID-VkWriteDescriptorSet-descriptorType-07683)";
const char* const V02995 = "(VUID-VkWriteDescriptorSet-descriptorType-02995)";

/// A stand-in for a real handle, as the tests make one: never used, only compared with VK_NULL_HANDLE.
template <typename H>
H Fake(uintptr_t n)
{
    H h{};
    std::memcpy(&h, &n, sizeof(n) < sizeof(h) ? sizeof(n) : sizeof(h));
    return h;
}

VkWriteDescriptorSet Write(VkDescriptorType type, const VkDescriptorBufferInfo* buffers,
                           const VkDescriptorImageInfo* images = nullptr, const VkBufferView* views = nullptr)
{
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.descriptorType = type;
    w.descriptorCount = 1u;
    w.pBufferInfo = buffers;
    w.pImageInfo = images;
    w.pTexelBufferView = views;
    return w;
}

/// The problems for one write, with the feature on or off.
Problems One(const VkWriteDescriptorSet& w, bool feature) { return ValidateNullDescriptors(std::span(&w, 1u), feature); }

RobustnessSupport Everything()
{
    RobustnessSupport s;
    s.robustBufferAccess = s.robustness2 = s.robustBufferAccess2 = s.robustImageAccess2 = s.nullDescriptor = true;
    return s;
}
} // namespace

TRACE(step7)
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 78 traces").SetValidation(true).Build();   //~
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }   //~
    auto made = DeviceBuilder().SetPresentRequired(false).Build(*instance);   //~
    if (!made) { std::printf("no device: %s\n", made.GetError().Detail().c_str()); std::exit(2); }   //~
    const Device& device = *made;   //~
    uint32_t n = 0u;   //~
    vkEnumerateDeviceExtensionProperties(device.PhysicalHandle(), nullptr, &n, nullptr);   //~
    std::vector<VkExtensionProperties> ext(n);   //~
    vkEnumerateDeviceExtensionProperties(device.PhysicalHandle(), nullptr, &n, ext.data());   //~
    bool listed = false;   //~
    for (const VkExtensionProperties& e : ext) listed = listed || std::strcmp(e.extensionName, "VK_EXT_robustness2") == 0;   //~
    RobustnessSupport s = QueryRobustness(device.PhysicalHandle());
                                                      // s.robustness2: true: the GPU lists VK_EXT_robustness2
    CHECK(listed && s.robustness2);
    bool all = s.robustBufferAccess && s.robustBufferAccess2 && s.robustImageAccess2 && s.nullDescriptor;
                                                      // all: true, as in Step 2's first lines
    CHECK(all);
    WRONG("query_not_chained", !all && s.robustness2 && !s.robustBufferAccess2 && !s.robustImageAccess2 && !s.nullDescriptor);
    WRONG("image_as_buffer", s.robustImageAccess2);   // the right answer by luck: both are true here
    VkDeviceSize a = s.storageAlignment;              // a: 1, and s.uniformAlignment is 1 too
    CHECK(a == 1u && s.uniformAlignment == 1u);
    WRONG("alignments_swapped", s.storageAlignment == 1u && s.uniformAlignment == 1u);
}

TRACE(step8)
{
    RobustnessSupport s = Everything();   //~
    RobustnessRequest request;
    request.bufferAccess2 = true;                     // request: robustBufferAccess2, nothing else
    CHECK(request.bufferAccess2 && !request.bufferAccess && !request.imageAccess2 && !request.nullDescriptor);
    Result<RobustnessPlan> plan = PlanRobustness(s, request);
                                                      // plan: a value: robustBufferAccess and robustBufferAccess2 true,
                                                      //   robustImageAccess2 and nullDescriptor false, needsRobustness2 true
    CHECK(plan.HasValue() && plan->robustBufferAccess && plan->robustBufferAccess2 && !plan->robustImageAccess2 &&
          !plan->nullDescriptor && plan->needsRobustness2);
    WRONG("two_without_one", plan.HasValue() && !plan->robustBufferAccess && plan->robustBufferAccess2);
    DeviceBuilder builder;
    RobustnessChain chain;
    ApplyRobustness(builder, *plan, chain);           // builder.Desc().extensionStructs: &chain.core, then &chain.robustness2
                                                      // chain.core.features.robustBufferAccess: VK_TRUE
                                                      // chain.robustness2: robustBufferAccess2 VK_TRUE, the other two VK_FALSE
                                                      // builder.Desc().requiredExtensions: "VK_EXT_robustness2"
    CHECK(builder.Desc().extensionStructs.size() == 2u && builder.Desc().extensionStructs[0] == &chain.core &&
          builder.Desc().extensionStructs[1] == &chain.robustness2);
    WRONG("local_structure", builder.Desc().extensionStructs.size() == 2u &&
                                 builder.Desc().extensionStructs[1] != &chain.robustness2);
    CHECK(chain.core.features.robustBufferAccess == VK_TRUE);
    CHECK(chain.robustness2.robustBufferAccess2 == VK_TRUE && chain.robustness2.robustImageAccess2 == VK_FALSE &&
          chain.robustness2.nullDescriptor == VK_FALSE);
    CHECK(builder.Desc().requiredExtensions.size() == 1u && builder.Desc().requiredExtensions[0] == "VK_EXT_robustness2");
    CHECK(builder.Desc().optionalExtensions.empty());
}

TRACE(byhand_step8)
{
    // The table's rows.
    Result<RobustnessPlan> none = PlanRobustness(Everything(), {});
    CHECK(none.HasValue() && !none->robustBufferAccess && !none->robustBufferAccess2 && !none->robustImageAccess2 &&
          !none->nullDescriptor && !none->needsRobustness2);
    {
        DeviceBuilder b;
        RobustnessChain chain;
        ApplyRobustness(b, *none, chain);
        CHECK(b.Desc().extensionStructs.empty() && b.Desc().requiredExtensions.empty());
    }
    RobustnessRequest loose;
    loose.bufferAccess = true;
    Result<RobustnessPlan> one = PlanRobustness(Everything(), loose);
    CHECK(one.HasValue() && one->robustBufferAccess && !one->robustBufferAccess2 && !one->robustImageAccess2 &&
          !one->nullDescriptor && !one->needsRobustness2);
    {
        DeviceBuilder b;
        RobustnessChain chain;
        ApplyRobustness(b, *one, chain);
        CHECK(b.Desc().extensionStructs.size() == 1u && b.Desc().extensionStructs[0] == &chain.core);
        CHECK(chain.core.features.robustBufferAccess == VK_TRUE && b.Desc().requiredExtensions.empty());
    }
    RobustnessRequest nulls;
    nulls.nullDescriptor = true;
    Result<RobustnessPlan> n = PlanRobustness(Everything(), nulls);
    CHECK(n.HasValue() && n->nullDescriptor && n->needsRobustness2 && !n->robustBufferAccess && !n->robustBufferAccess2);
    {
        DeviceBuilder b;
        RobustnessChain chain;
        ApplyRobustness(b, *n, chain);
        CHECK(b.Desc().extensionStructs.size() == 1u && b.Desc().extensionStructs[0] == &chain.robustness2);
        CHECK(chain.robustness2.nullDescriptor == VK_TRUE && chain.robustness2.robustBufferAccess2 == VK_FALSE);
        CHECK(b.Desc().requiredExtensions.size() == 1u && b.Desc().requiredExtensions[0] == "VK_EXT_robustness2");
    }
    RobustnessRequest images;
    images.imageAccess2 = true;
    Result<RobustnessPlan> im = PlanRobustness(Everything(), images);
    CHECK(im.HasValue() && im->robustImageAccess2 && im->needsRobustness2 && !im->robustBufferAccess &&
          !im->robustBufferAccess2 && !im->nullDescriptor);
    {
        DeviceBuilder b;
        RobustnessChain chain;
        ApplyRobustness(b, *im, chain);
        CHECK(b.Desc().extensionStructs.size() == 1u && b.Desc().extensionStructs[0] == &chain.robustness2);
        CHECK(chain.robustness2.robustImageAccess2 == VK_TRUE && chain.robustness2.robustBufferAccess2 == VK_FALSE &&
              chain.robustness2.nullDescriptor == VK_FALSE);
        CHECK(b.Desc().requiredExtensions.size() == 1u && b.Desc().requiredExtensions[0] == "VK_EXT_robustness2");
    }
    RobustnessSupport old;
    old.robustBufferAccess = true;   // a GPU without the extension
    RobustnessRequest two;
    two.bufferAccess2 = two.nullDescriptor = true;
    Result<RobustnessPlan> refused = PlanRobustness(old, two);
    CHECK(!refused.HasValue() && refused.GetError().Code() == ErrorCode::FeatureUnsupported &&
          refused.GetError().Detail() == "the device lacks robustBufferAccess2, nullDescriptor");
    WRONG("first_lacking_only", !refused.HasValue() && refused.GetError().Detail() == "the device lacks robustBufferAccess2");
    Result<RobustnessPlan> nothing = PlanRobustness(RobustnessSupport{}, loose);
    CHECK(!nothing.HasValue() && nothing.GetError().Code() == ErrorCode::FeatureUnsupported &&
          nothing.GetError().Detail() == "the device lacks robustBufferAccess");
    // The last By-hand question: robustBufferAccess2 without robustBufferAccess, asked for bufferAccess2.
    RobustnessSupport odd = Everything();
    odd.robustBufferAccess = false;
    RobustnessRequest only2;
    only2.bufferAccess2 = true;
    Result<RobustnessPlan> p = PlanRobustness(odd, only2);
    CHECK(!p.HasValue() && p.GetError().Detail() == "the device lacks robustBufferAccess");
    WRONG("request_not_plan", p.HasValue() && p->robustBufferAccess);
}

TRACE(step9)
{
    VkDeviceSize a = RobustRangeBytes(128u, 0u, 18u, 4u);             // a: 20: 18 rounded up to a multiple of 4
    CHECK(a == 20u);
    VkDeviceSize b = RobustRangeBytes(128u, 0u, 18u, 1u);             // b: 18: an alignment of 1, the course's GPU
    CHECK(b == 18u);
    VkDeviceSize c = RobustRangeBytes(128u, 16u, VK_WHOLE_SIZE, 4u);  // c: 112: the rest of 128 bytes from byte 16
    CHECK(c == 112u && c == 128u - 16u);
    WRONG("whole_not_converted", c == 0u);
    WRONG("whole_is_buffer", c == 128u);
}

TRACE(byhand_step9)
{
    CHECK(RobustRangeBytes(128u, 0u, 16u, 4u) == 16u);
    CHECK(RobustRangeBytes(128u, 0u, 1u, 256u) == 256u);
    CHECK(RobustRangeBytes(128u, 0u, 0u, 4u) == 0u);
    CHECK(RobustRangeBytes(130u, 0u, VK_WHOLE_SIZE, 4u) == 132u);
    CHECK(RobustRangeBytes(128u, 128u, VK_WHOLE_SIZE, 4u) == 0u);
    CHECK(RobustRangeBytes(128u, 0u, 18u, 8u) == 24u && RobustRangeBytes(128u, 0u, 24u, 8u) == 24u);   // the first answer
    CHECK(VK_WHOLE_SIZE == ~0ull && (VK_WHOLE_SIZE - 3u) % 4u == 0u && VK_WHOLE_SIZE + 1u == 0u);   // the second answer's wrap
    CHECK(128u - 16u == 112u && 128u + 0u == 16u + 112u);
    CHECK((13u & ~4u) == 9u && 13u == 0b1101u && 9u == 0b1001u);   // the reminder's example
}

TRACE(step10)
{
    VkDescriptorBufferInfo infos[2] = {NullBufferInfo(), {VK_NULL_HANDLE, 0u, 64u}};
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    write.descriptorCount = 2u;
    write.pBufferInfo = infos;                        // write: two storage buffers, element 1 with a range of 64
    CHECK(infos[0].buffer == VK_NULL_HANDLE && infos[0].offset == 0u && infos[0].range == VK_WHOLE_SIZE);
    CHECK(infos[1].buffer == VK_NULL_HANDLE && infos[1].range == 64u);
    std::vector<std::string> on = ValidateNullDescriptors(std::span(&write, 1u), true);
                                                      // on: 1 problem, "write 0, element 1: " ... "not 0 and 64"
                                                      //   ... "(VUID-VkDescriptorBufferInfo-buffer-02999)"
    CHECK(on.size() == 1u && Starts(on[0], "write 0, element 1: ") && Has(on[0], "not 0 and 64") && Ends(on[0], V02999));
    std::vector<std::string> off = ValidateNullDescriptors(std::span(&write, 1u), false);
                                                      // off: 3 problems: element 0's 02998, element 1's 02998,
                                                      //   then element 1's 02999
    CHECK(off.size() == 3u && Starts(off[0], "write 0, element 0: ") && Ends(off[0], V02998) &&
          Starts(off[1], "write 0, element 1: ") && Ends(off[1], V02998) &&
          Starts(off[2], "write 0, element 1: ") && Ends(off[2], V02999));
    WRONG("only_element_0", off.size() == 1u && Starts(off[0], "write 0, element 0: ") && Ends(off[0], V02998));
}

TRACE(byhand_step10)
{
    // The first By-hand question: element 0 at offset 16, the feature on.
    {
        VkDescriptorBufferInfo infos[2] = {{VK_NULL_HANDLE, 16u, VK_WHOLE_SIZE}, {VK_NULL_HANDLE, 0u, 64u}};
        VkWriteDescriptorSet w = Write(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, infos);
        w.descriptorCount = 2u;
        Problems p = One(w, true);
        CHECK(p.size() == 2u && Starts(p[0], "write 0, element 0: ") && Has(p[0], "not 16 and VK_WHOLE_SIZE") &&
              Ends(p[0], V02999) && Starts(p[1], "write 0, element 1: ") && Has(p[1], "not 0 and 64") && Ends(p[1], V02999));
    }
    // The table, row by row.
    const VkDescriptorBufferInfo null = NullBufferInfo();
    const VkDescriptorBufferInfo at16{VK_NULL_HANDLE, 16u, VK_WHOLE_SIZE};
    for (VkDescriptorType t : {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                               VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC})
    {
        Problems off = One(Write(t, &null), false), on = One(Write(t, &null), true);
        CHECK(off.size() == 1u && Starts(off[0], "write 0, element 0: ") && Ends(off[0], V02998) && on.empty());
        Problems off16 = One(Write(t, &at16), false), on16 = One(Write(t, &at16), true);
        CHECK(off16.size() == 2u && Ends(off16[0], V02998) && Ends(off16[1], V02999) &&
              Has(off16[1], "not 16 and VK_WHOLE_SIZE"));
        CHECK(on16.size() == 1u && Ends(on16[0], V02999));
    }
    const VkDescriptorImageInfo noView{VK_NULL_HANDLE, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL};
    for (VkDescriptorType t : {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                               VK_DESCRIPTOR_TYPE_STORAGE_IMAGE})
    {
        Problems off = One(Write(t, nullptr, &noView), false), on = One(Write(t, nullptr, &noView), true);
        CHECK(off.size() == 1u && Ends(off[0], V02997) && on.empty());
    }
    {
        Problems off = One(Write(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, nullptr, &noView), false);
        Problems on = One(Write(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, nullptr, &noView), true);
        CHECK(off.size() == 1u && Ends(off[0], V07683) && on.size() == 1u && Ends(on[0], V07683));
    }
    const VkBufferView noTexel = VK_NULL_HANDLE;
    for (VkDescriptorType t : {VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER})
    {
        Problems off = One(Write(t, nullptr, nullptr, &noTexel), false), on = One(Write(t, nullptr, nullptr, &noTexel), true);
        CHECK(off.size() == 1u && Ends(off[0], V02995) && on.empty());
    }
    // Real resources, not VK_NULL_HANDLE: nothing, the buffer even at offset 16 with a range of 64.
    const VkDescriptorBufferInfo real{Fake<VkBuffer>(1u), 16u, 64u};
    const VkDescriptorImageInfo view{VK_NULL_HANDLE, Fake<VkImageView>(2u), VK_IMAGE_LAYOUT_GENERAL};
    const VkBufferView texel = Fake<VkBufferView>(3u);
    for (bool f : {false, true})
    {
        for (VkDescriptorType t : {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                   VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC})
            CHECK(One(Write(t, &real), f).empty());
        for (VkDescriptorType t : {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                                   VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT})
            CHECK(One(Write(t, nullptr, &view), f).empty());
        for (VkDescriptorType t : {VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER})
            CHECK(One(Write(t, nullptr, nullptr, &texel), f).empty());
        // A sampler: no resource to look at.
        CHECK(One(Write(VK_DESCRIPTOR_TYPE_SAMPLER, nullptr, &noView), f).empty());
        // A write whose array for its type is a null pointer: nothing, and nothing read through it.
        for (VkDescriptorType t : {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                   VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC,
                                   VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                                   VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
                                   VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER})
            CHECK(One(Write(t, nullptr), f).empty());
    }
}
