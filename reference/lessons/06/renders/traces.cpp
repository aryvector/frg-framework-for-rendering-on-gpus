// Lesson 06's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 06 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
#include <Core/Flags.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/Device.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <string_view>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;

// Step 10's GPU, made again where a later trace starts from it (the page says "Step 10's gpu").
static DeviceDescription Step10Gpu()
{
    DeviceDescription gpu;
    gpu.name = "big";
    gpu.type = DeviceType::DiscreteGpu;
    gpu.apiVersion = ApiVersion{1u, 3u};
    gpu.deviceLocalBytes = 8ull << 30;
    gpu.subgroupOps = SubgroupOp::Basic | SubgroupOp::Vote;
    gpu.extensions = {"VK_KHR_swapchain"};
    gpu.queueFamilies = {QueueFamilyDescription{true, true, true, true, 1u}};
    return gpu;
}
static DeviceRequirements Step10Need()
{
    DeviceRequirements need;
    need.requiredExtensions = {"VK_KHR_swapchain"};
    return need;
}

// ------------------------------------------------------------------------------------------------ Step 5 and 6

TRACE(byhand_step5)
{
    // Step 5's table: the sType numbers of three structures, and where pNext lies
    CHECK(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO == 3 && VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES == 51);
    CHECK(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES == 53);
    CHECK(offsetof(VkDeviceCreateInfo, pNext) == 8u && offsetof(VkPhysicalDeviceVulkan12Features, pNext) == 8u);
    // the chain of the table, linked by hand, walked as the driver would
    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &v13};
    VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v12};
    std::vector<int> seen;
    for (auto* n = static_cast<const VkBaseInStructure*>(info.pNext); n != nullptr; n = n->pNext) seen.push_back(int(n->sType));
    CHECK(seen == (std::vector<int>{51, 53}));
}

TRACE(step6)
{
    DeviceFeatureSet set;                                               // no feature asked yet
    CHECK(set.Features().empty() && set.NeedsGraphics());
    set.Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)     // features: meshShader, required
       .Require(&VkPhysicalDeviceFeatures::samplerAnisotropy)           //         + samplerAnisotropy, required
       .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);     //         + shaderFloat16, optional
    CHECK(set.Features().size() == 3u && set.Features()[0].required && set.Features()[1].required && !set.Features()[2].required);
    CHECK(set.Features()[0].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT && set.Features()[0].offset == 20u);
    CHECK(set.Features()[1].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 && set.Features()[1].offset == 92u);
    CHECK(set.Features()[2].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES && set.Features()[2].offset == 44u);
}

TRACE(byhand_deeper)
{
    // Step 6's Deeper: the headers' feature structures, members and names; none may repeat in a chain
    CHECK(VK_HEADER_VERSION == 357);
    size_t members = 0, repeatable = 0;
    std::vector<std::string_view> names;
    for (const FeatureStructInfo& fs : kFeatureStructs)
    {
        members += fs.members.size();
        repeatable += MayRepeatInChain(fs.sType) ? 1u : 0u;
        for (const FeatureMember& m : fs.members) names.push_back(m.name);
    }
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    CHECK(std::size(kFeatureStructs) == 267u && members == 633u && names.size() == 534u && repeatable == 0u);
    CHECK(MayRepeatInChain(VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO) && MayRepeatInChain(VK_STRUCTURE_TYPE_DEVICE_DEVICE_MEMORY_REPORT_CREATE_INFO_EXT));
    // the mesh-shader structure: 40 bytes, meshShader at 20
    CHECK(sizeof(VkPhysicalDeviceMeshShaderFeaturesEXT) == 40u && offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShader) == 20u);
    // Going deeper: the weights' gaps, and 10,000 GiB against 10,001 for "other" against a CPU GPU with none
    const DeviceRequirements need = Step10Need();
    auto make = [](DeviceType t, uint64_t gib) { DeviceDescription g = Step10Gpu(); g.type = t; g.deviceLocalBytes = gib << 30; return g; };
    const int d = ScoreDevice(make(DeviceType::DiscreteGpu, 0), need).score, i = ScoreDevice(make(DeviceType::IntegratedGpu, 0), need).score;
    const int v = ScoreDevice(make(DeviceType::VirtualGpu, 0), need).score, c = ScoreDevice(make(DeviceType::Cpu, 0), need).score;
    const int o = ScoreDevice(make(DeviceType::Other, 0), need).score;
    CHECK(d - i == 500000 && i - v == 300000 && v - c == 190000 && c - o == 10000);
    const DeviceDescription cpu = make(DeviceType::Cpu, 0), o10000 = make(DeviceType::Other, 10000), o10001 = make(DeviceType::Other, 10001);
    CHECK(ScoreDevice(o10000, need).score == ScoreDevice(cpu, need).score);
    CHECK(SelectBestDevice({cpu, o10000}, need) == std::optional<size_t>{0u} && SelectBestDevice({o10000, cpu}, need) == std::optional<size_t>{0u});
    CHECK(SelectBestDevice({cpu, o10001}, need) == std::optional<size_t>{1u} && SelectBestDevice({o10001, cpu}, need) == std::optional<size_t>{0u});
    // Step 17's "feature 44 of type 51": shaderFloat16 in VkPhysicalDeviceVulkan12Features
    CHECK(int(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES) == 51 && offsetof(VkPhysicalDeviceVulkan12Features, shaderFloat16) == 44u);
    // the largest score here is about a million, far below an int's limit
    CHECK(std::numeric_limits<int>::max() == 2147483647);
}

// ------------------------------------------------------------------------------------------------ Step 8

TRACE(step8)
{
    SubgroupOps has = SubgroupOps::FromMask(0b1011);    // has:  Ballot, Vote, Basic       (mask 11)
    CHECK(has.Mask() == 11u && has.Contains(SubgroupOp::Ballot) && has.Contains(SubgroupOp::Vote) && has.Contains(SubgroupOp::Basic));
    SubgroupOps want = SubgroupOps::FromMask(0b1100);   // want: Ballot, Arithmetic        (mask 12)
    CHECK(want.Mask() == 12u);
    bool all = has.Contains(want);                      // false: Arithmetic is missing
    CHECK(!all);
    WRONG("contains_any", all);                         // a GPU without Arithmetic would be taken
    bool any = has.Intersects(want);                    // true: Ballot is in both
    CHECK(any);
    bool none = SubgroupOps{}.Empty();                  // true: a new set has no bits
    CHECK(none);
}

TRACE(byhand_step8)
{
    const SubgroupOps has = SubgroupOps::FromMask(0b1011);
    // "has.Contains(FromMask(0b0011))": true; a version that compares the masks for equality says false
    CHECK(has.Contains(SubgroupOps::FromMask(0b0011)));
    WRONG("contains_exact", !has.Contains(SubgroupOps::FromMask(0b0011)));
    // an empty set asked for: Contains true, Intersects false
    CHECK(has.Contains(SubgroupOps{}) && !has.Intersects(SubgroupOps{}));
    // FromMask(0) is empty, FromMask(5) keeps 5
    CHECK(SubgroupOps::FromMask(0).Empty() && SubgroupOps::FromMask(5).Mask() == 5u && !SubgroupOps{SubgroupOp::Quad}.Empty());
    // the table: a set contains itself; Basic does not intersect Arithmetic; one bit is not empty
    CHECK(has.Contains(has) && !SubgroupOps{SubgroupOp::Basic}.Intersects(SubgroupOps{SubgroupOp::Arithmetic}));
    CHECK(!SubgroupOps{SubgroupOp::Ballot}.Empty());
    // E1: every device test asks for no operation (requiredSubgroupOps empty) and expects a suitable GPU
    CHECK(DeviceRequirements{}.requiredSubgroupOps.Empty());
}

// ------------------------------------------------------------------------------------------------ Step 9

TRACE(step9)
{
    SubgroupOps ops{SubgroupOp::Basic};                  // ops:  Basic                 (mask 1)
    CHECK(ops.Mask() == 1u);
    ops |= SubgroupOp::Ballot;                           // ops:  Ballot, Basic         (mask 9)
    CHECK(ops.Mask() == 9u);
    SubgroupOps more = ops | SubgroupOp::Vote;           // more: Ballot, Vote, Basic   (mask 11); ops is still 9
    CHECK(more.Mask() == 11u && ops.Mask() == 9u);
    SubgroupOps same = SubgroupOp::Vote | ops;           // the bit on the left: mask 11 as well
    CHECK(same.Mask() == 11u);
    SubgroupOps both = ops & SubgroupOps::FromMask(0b1100);   // both: Ballot           (mask 8)
    CHECK(both.Mask() == 8u);
    WRONG("and_ors", both.Mask() == 13u);
    SubgroupOps one = ops & SubgroupOp::Ballot;          // one:  Ballot                (mask 8)
    CHECK(one.Mask() == 8u);
    ops &= SubgroupOp::Basic;                            // ops:  Basic                 (mask 1)
    CHECK(ops.Mask() == 1u);
}

TRACE(byhand_step9)
{
    // the tests' own: A |= B gives 3, then &= (B and C) leaves 2; set & bit
    SubgroupOps f{SubgroupOp::Basic};
    f |= SubgroupOps{SubgroupOp::Vote};
    CHECK(f.Mask() == 3u);
    f &= SubgroupOps{SubgroupOp::Vote} | SubgroupOps{SubgroupOp::Arithmetic};
    CHECK(f.Mask() == 2u);
    // (ops |= a) |= b chains: |= returns the set itself
    SubgroupOps g{SubgroupOp::Basic};
    (g |= SubgroupOp::Vote) |= SubgroupOp::Quad;
    CHECK(g.Mask() == (1u | 2u | 128u));
    CHECK(((SubgroupOps{SubgroupOp::Basic} | SubgroupOp::Vote) & SubgroupOp::Vote).Mask() == 2u);
    // the header's own two-bit operator, built on yours
    CHECK((SubgroupOp::Basic | SubgroupOp::Vote).Mask() == 3u);
}

// ------------------------------------------------------------------------------------------------ Step 10

TRACE(step10)
{
    DeviceDescription gpu;                                  // a GPU, described by hand
    gpu.name = "big";                                       // its name, for messages
    gpu.type = DeviceType::DiscreteGpu;                     // a graphics card of its own
    gpu.apiVersion = ApiVersion{1u, 3u};                    // Vulkan 1.3
    gpu.deviceLocalBytes = 8ull << 30;                      // 8 GiB of its own memory
    gpu.subgroupOps = SubgroupOp::Basic | SubgroupOp::Vote; // two subgroup operations
    gpu.extensions = {"VK_KHR_swapchain"};                  // one device extension
    gpu.queueFamilies = {QueueFamilyDescription{true, true, true, true, 1u}};
                                                            // family 0: graphics, compute, transfer,
                                                            // present; 1 queue
    DeviceRequirements need;                                // the defaults: Vulkan 1.3 or later,
                                                            // and a family that can present
    CHECK(need.minimumApiVersion == ApiVersion(1u, 3u) && need.needsPresent && !need.needsCompute && need.requiredSubgroupOps.Empty());
    need.requiredExtensions = {"VK_KHR_swapchain"};         // and this extension

    DeviceVerdict v = ScoreDevice(gpu, need);               // v: suitable, queueFamily 0, rejectReason "",
                                                            //    score: the discrete weight + 8
    CHECK(v.suitable && v.queueFamily == std::optional<uint32_t>{0u} && v.rejectReason.empty());
    CHECK(v.score == 1000000 + 8);
}

TRACE(byhand_step10)
{
    const DeviceRequirements need = Step10Need();
    auto with = [](auto change) { DeviceDescription g = Step10Gpu(); change(g); return g; };
    // the table of further cases, one change each
    DeviceVerdict v = ScoreDevice(with([](DeviceDescription& g) { g.apiVersion = ApiVersion(1u, 4u, 0u, 1u); }), need);
    CHECK(!v.suitable && v.rejectReason.find("variant") != std::string::npos);
    CHECK(v.rejectReason == "its version is not a Vulkan version (variant 1)");
    WRONG("score_no_isvulkan", v.suitable);                 // variant 1, 1.4: taken as above 1.3
    v = ScoreDevice(with([](DeviceDescription& g) { g.apiVersion = ApiVersion{1u, 2u}; }), need);
    CHECK(!v.suitable && v.rejectReason == "Vulkan 1.2, below the 1.3 required");
    v = ScoreDevice(with([](DeviceDescription& g) { g.extensions.clear(); }), need);
    CHECK(!v.suitable && v.rejectReason == "missing extension VK_KHR_swapchain");
    {
        DeviceRequirements ballot = need; ballot.requiredSubgroupOps = SubgroupOp::Basic | SubgroupOp::Ballot;
        v = ScoreDevice(Step10Gpu(), ballot);
        CHECK(!v.suitable && v.rejectReason == "missing required subgroup operations");
        DeviceRequirements basic = need; basic.requiredSubgroupOps = SubgroupOps{SubgroupOp::Basic};
        CHECK(ScoreDevice(Step10Gpu(), basic).suitable);    // more is fine
    }
    v = ScoreDevice(with([](DeviceDescription& g) {
        g.queueFamilies = {QueueFamilyDescription{true, false, false, false, 1u}, QueueFamilyDescription{true, true, true, true, 1u}}; }), need);
    CHECK(v.suitable && v.queueFamily == std::optional<uint32_t>{1u});
    v = ScoreDevice(with([](DeviceDescription& g) {
        g.queueFamilies = {QueueFamilyDescription{true, true, true, true, 0u}, QueueFamilyDescription{true, true, true, true, 1u}}; }), need);
    CHECK(v.queueFamily == std::optional<uint32_t>{1u});
    {
        DeviceRequirements compute = need; compute.needsCompute = true;
        v = ScoreDevice(with([](DeviceDescription& g) {
            g.queueFamilies = {QueueFamilyDescription{true, false, true, true, 1u}, QueueFamilyDescription{true, true, true, true, 1u}}; }), compute);
        CHECK(v.queueFamily == std::optional<uint32_t>{1u});
    }
    v = ScoreDevice(with([](DeviceDescription& g) {
        g.queueFamilies = {QueueFamilyDescription{true, true, true, true, 1u}, QueueFamilyDescription{true, true, true, true, 4u}}; }), need);
    CHECK(v.queueFamily == std::optional<uint32_t>{0u});
    {
        const DeviceDescription headless = with([](DeviceDescription& g) { g.queueFamilies = {QueueFamilyDescription{true, true, true, false, 1u}}; });
        v = ScoreDevice(headless, need);
        CHECK(!v.suitable && v.rejectReason == "no queue family satisfies all requirements");
        DeviceRequirements noPresent = need; noPresent.needsPresent = false;
        CHECK(ScoreDevice(headless, noPresent).suitable);
    }
    // the types in order
    int s[5];
    const DeviceType types[5] = {DeviceType::DiscreteGpu, DeviceType::IntegratedGpu, DeviceType::VirtualGpu, DeviceType::Cpu, DeviceType::Other};
    for (int i = 0; i < 5; ++i) { DeviceDescription g = Step10Gpu(); g.type = types[i]; s[i] = ScoreDevice(g, need).score; }
    CHECK(s[0] > s[1] && s[1] > s[2] && s[2] > s[3] && s[3] > s[4]);
    // By hand: 1.2 and no extensions: the version's reason, the first check that fails
    v = ScoreDevice(with([](DeviceDescription& g) { g.apiVersion = ApiVersion{1u, 2u}; g.extensions.clear(); }), need);
    CHECK(v.rejectReason == "Vulkan 1.2, below the 1.3 required");
    // By hand: 1,024 GiB integrated against a discrete GPU with none; memory in MiB overturns the type
    const DeviceDescription huge = with([](DeviceDescription& g) { g.type = DeviceType::IntegratedGpu; g.deviceLocalBytes = 1024ull << 30; });
    const DeviceDescription none = with([](DeviceDescription& g) { g.deviceLocalBytes = 0u; });
    CHECK(ScoreDevice(none, need).score > ScoreDevice(huge, need).score);
    CHECK(ScoreDevice(huge, need).score == 500000 + 1024 && ScoreDevice(none, need).score == 1000000);
    WRONG("memory_mib", ScoreDevice(huge, need).score == 500000 + 1048576 && ScoreDevice(huge, need).score > ScoreDevice(none, need).score);
    // By hand: an "other" GPU with less than 1 GiB scores 0
    const DeviceDescription other = with([](DeviceDescription& g) { g.type = DeviceType::Other; g.deviceLocalBytes = (1ull << 30) - 1u; });
    CHECK(ScoreDevice(other, need).suitable && ScoreDevice(other, need).score == 0);
    // Deeper: 64 GiB integrated below 1 GiB discrete
    const DeviceDescription big64 = with([](DeviceDescription& g) { g.type = DeviceType::IntegratedGpu; g.deviceLocalBytes = 64ull << 30; });
    const DeviceDescription one = with([](DeviceDescription& g) { g.deviceLocalBytes = 1ull << 30; });
    CHECK(ScoreDevice(big64, need).score == 500064 && ScoreDevice(one, need).score == 1000001);
    const DeviceDescription big24 = with([](DeviceDescription& g) { g.deviceLocalBytes = 24ull << 30; });
    CHECK(ScoreDevice(big24, need).score > ScoreDevice(one, need).score);
}

// ------------------------------------------------------------------------------------------------ Step 11

TRACE(step11)
{
    DeviceDescription gpu = Step10Gpu();                                //~
    DeviceRequirements need = Step10Need();                             //~
    DeviceDescription old = gpu;                                        // old: Step 10's GPU,
    old.name = "old";                                                   //   named "old",
    old.apiVersion = ApiVersion{1u, 1u};                                //   but Vulkan 1.1
    old.deviceLocalBytes = 48ull << 30;                                 //   and 48 GiB
    DeviceDescription modest = gpu;                                     // modest: Step 10's GPU,
    modest.name = "modest";                                             //   named "modest",
    modest.type = DeviceType::IntegratedGpu;                            //   but built into the processor

    std::vector<DeviceDescription> gpus = {old, modest};                // gpus: [0] old, [1] modest
    std::optional<size_t> best = SelectBestDevice(gpus, need);          // best: 1. old is refused
    CHECK(best == std::optional<size_t>{1u});
    std::string text = DescribeRejections(gpus, need);                  // text: "old: Vulkan 1.1, below the 1.3 required\n"
                                                                        //       "modest: suitable\n"
    CHECK(text == "old: Vulkan 1.1, below the 1.3 required\nmodest: suitable\n");
}

TRACE(byhand_step11)
{
    const DeviceRequirements need = Step10Need();
    // ties: two identical GPUs give 0; with >= the later one
    std::vector<DeviceDescription> twins = {Step10Gpu(), Step10Gpu()};
    CHECK(SelectBestDevice(twins, need) == std::optional<size_t>{0u});
    WRONG("select_ge", SelectBestDevice(twins, need) == std::optional<size_t>{1u});
    // nothing suitable, and no devices at all
    DeviceDescription old = Step10Gpu(); old.apiVersion = ApiVersion{1u, 0u};
    CHECK(!SelectBestDevice({old}, need).has_value() && !SelectBestDevice({}, need).has_value());
    // a refused discrete GPU before a usable "other" device with 0 bytes, which scores 0
    DeviceDescription tooOld = Step10Gpu(); tooOld.apiVersion = ApiVersion{1u, 1u};
    DeviceDescription zero = Step10Gpu(); zero.type = DeviceType::Other; zero.deviceLocalBytes = 0u;
    std::vector<DeviceDescription> pair = {tooOld, zero};
    CHECK(ScoreDevice(tooOld, need).score == 0 && ScoreDevice(zero, need).score == 0);
    CHECK(SelectBestDevice(pair, need) == std::optional<size_t>{1u});
    WRONG("select_no_skip", SelectBestDevice(pair, need) == std::optional<size_t>{0u});   // the refused one is taken
    WRONG("select_strict_start", !SelectBestDevice(pair, need).has_value());             // nothing is taken
    // Step 3's table: a graphics card of Vulkan 1.1 with 48 GiB, an integrated GPU of 1.3 with 8 GiB, a CPU one of 1.3
    DeviceDescription card = Step10Gpu(); card.apiVersion = ApiVersion{1u, 1u}; card.deviceLocalBytes = 48ull << 30;
    DeviceDescription inside = Step10Gpu(); inside.type = DeviceType::IntegratedGpu;
    DeviceDescription cpu = Step10Gpu(); cpu.type = DeviceType::Cpu;
    CHECK(ScoreDevice(card, need).rejectReason == "Vulkan 1.1, below the 1.3 required");
    CHECK(ScoreDevice(inside, need).suitable && ScoreDevice(cpu, need).suitable);
    CHECK(ScoreDevice(inside, need).score > ScoreDevice(cpu, need).score);
    std::vector<DeviceDescription> three = {card, inside, cpu};
    CHECK(SelectBestDevice(three, need) == std::optional<size_t>{1u});
}

// ------------------------------------------------------------------------------------------------ Step 12

TRACE(step12)
{
    FeatureChain chain;                 // chain: empty. Head() is null, Length() is 0
    CHECK(chain.Head() == nullptr && chain.Length() == 0u);
    ChainNode a{1u}, b{2u}, c{3u};      // three nodes, of types 1, 2 and 3; each pNext null
    CHECK(a.pNext == nullptr && b.pNext == nullptr && c.pNext == nullptr);
    b.pNext = &a;                       // b still points at a, from some earlier use
    bool added = chain.Add(&a);         // added: true.  chain: a        a -> null
    CHECK(added && chain.Length() == 1u && chain.Head() == &a && a.pNext == nullptr);
    added = chain.Add(&b);              // added: true.  chain: a b      a -> b -> null   (b's old pointer is gone)
    CHECK(added && chain.Length() == 2u && a.pNext == &b && b.pNext == nullptr);
    WRONG("chain_no_clear", a.pNext == &b && b.pNext == &a);   // after chain.Add(&b): a -> b -> a, a loop
    added = chain.Add(&c);              // added: true.  chain: a b c    a -> b -> c -> null
    CHECK(added && chain.Length() == 3u && chain.Head() == &a && a.pNext == &b && b.pNext == &c && c.pNext == nullptr);
    WRONG("chain_no_clear", a.pNext == &b && b.pNext == &c && c.pNext == nullptr);   // after chain.Add(&c) the loop is gone
}

TRACE(byhand_step12)
{
    FeatureChain chain;
    ChainNode a{1u}, b{2u}, c{3u};
    b.pNext = &a;
    const bool added = chain.Add(&a) && chain.Add(&b) && chain.Add(&c);
    CHECK(added);
    // further cases
    const bool addedNull = chain.Add(nullptr);
    CHECK(!addedNull && chain.Length() == 3u);
    ChainNode d{2u};
    const bool addedD = chain.Add(&d);
    CHECK(!addedD && chain.Length() == 3u && c.pNext == nullptr);
    WRONG("chain_link_before_check", c.pNext == &d);          // the refused d is linked after c
    CHECK(chain.Contains(2u) && !chain.Contains(4u));
    // walking by pointer visits 3
    size_t visited = 0u;
    for (const ChainNode* n = chain.Head(); n != nullptr && visited < 4u; n = static_cast<const ChainNode*>(n->pNext)) ++visited;
    CHECK(visited == 3u);
    chain.Reset();
    CHECK(chain.Length() == 0u && chain.Head() == nullptr && a.pNext == nullptr && b.pNext == nullptr && c.pNext == nullptr);
    WRONG("chain_reset_no_unlink", a.pNext == &b && b.pNext == &c);   // the nodes still point at each other
}

// ------------------------------------------------------------------------------------------------ Step 13

TRACE(step13)
{
    bool g1 = CanChainVulkan11Features(ApiVersion{1u, 1u});        // false: this structure came with 1.2
    CHECK(!g1);
    WRONG("gate11_from_11", g1);
    bool g2 = CanChainVulkan11Features(ApiVersion{1u, 2u});        // true
    CHECK(g2);
    bool g3 = CanChainVulkan13Features(ApiVersion{1u, 3u, 275u});  // true: the patch takes no part
    CHECK(g3);
    WRONG("gate13_gt", !g3);
    bool g4 = CanChainVulkan13Features(ApiVersion{1u, 4u});        // true
    CHECK(g4);
    bool g5 = CanChainVulkan13Features(ApiVersion{1u, 3u, 0u, 1u});// false: variant 1 is not Vulkan
    CHECK(!g5);
}

TRACE(byhand_step13)
{
    CHECK(CanChainVulkan12Features(ApiVersion{1u, 2u}) && !CanChainVulkan12Features(ApiVersion{1u, 1u}));
    CHECK(!CanChainVulkan11Features(ApiVersion{1u, 3u, 0u, 1u}) && !CanChainVulkan12Features(ApiVersion{1u, 3u, 0u, 1u}));
    CHECK(!CanChainVulkan13Features(ApiVersion{1u, 2u}) && !CanChainVulkan13Features(ApiVersion{1u, 1u}));
    CHECK(CanChainVulkan11Features(ApiVersion{1u, 3u}) && CanChainVulkan12Features(ApiVersion{1u, 3u}));
}

// ------------------------------------------------------------------------------------------------ Step 14

TRACE(step14)
{
    VkPhysicalDeviceRayQueryFeaturesKHR rayQuery{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
    VkPhysicalDeviceMeshShaderFeaturesEXT mesh{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
    VkPhysicalDeviceFeatures2 tail{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
                                                        // three structures, each with only its sType set

    std::vector<void*> list;                            // list: empty
    AppendExtensionStruct(list, &rayQuery);             // list: rayQuery
    CHECK(list.size() == 1u && list[0] == &rayQuery);
    AppendExtensionStruct(list, &mesh);                 // list: rayQuery, mesh
    CHECK(list.size() == 2u && list[1] == &mesh);
    void* head = LinkExtensionStructs(list, &tail);     // head: &rayQuery
                                                        // rayQuery -> mesh -> tail
    CHECK(head == &rayQuery && rayQuery.pNext == &mesh && mesh.pNext == &tail);
    WRONG("link_forward", head == &mesh && mesh.pNext == &rayQuery && rayQuery.pNext == &tail);
}

TRACE(step14_refused)
{
    VkPhysicalDeviceRayQueryFeaturesKHR rayQuery{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};   //~
    std::vector<void*> list{&rayQuery};                                                                   //~
    int assertions = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });   // each assertion adds 1 to assertions
    AppendExtensionStruct(list, nullptr);           // assertions 1.  list: rayQuery, unchanged
    CHECK(assertions == 1 && list.size() == 1u);
    AppendExtensionStruct(list, &rayQuery);         // assertions 2: the same structure again
    CHECK(assertions == 2 && list.size() == 1u);
    VkPhysicalDeviceRayQueryFeaturesKHR again{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
    AppendExtensionStruct(list, &again);            // assertions 3: a second of a type allowed once
    CHECK(assertions == 3 && list.size() == 1u);
    WRONG("append_every_type_repeats", assertions == 2 && list.size() == 2u);
    SetAssertHandler(nullptr);                      // back to the default handler
}

TRACE(byhand_step14)
{
    int assertions = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });
    // two VkDevicePrivateDataCreateInfo, a type Vulkan lets repeat: both kept; the second again: refused
    VkDevicePrivateDataCreateInfo p{VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO}, q{VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO};
    CHECK(MayRepeatInChain(VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO));
    CHECK(!MayRepeatInChain(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR));
    std::vector<void*> list;
    AppendExtensionStruct(list, &p); AppendExtensionStruct(list, &q);
    CHECK(assertions == 0 && list.size() == 2u);
    AppendExtensionStruct(list, &q);
    CHECK(assertions == 1 && list.size() == 2u);
    SetAssertHandler(nullptr);
    // an empty list gives the tail, or null with no tail
    VkPhysicalDeviceFeatures2 tail{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    void* emptyHead = LinkExtensionStructs({}, &tail);
    void* nothing = LinkExtensionStructs({});
    CHECK(emptyHead == &tail && nothing == nullptr);
    // the same structure twice in a list, linked: its pNext points at itself
    VkDevicePrivateDataCreateInfo self{VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO};
    void* selfHead = LinkExtensionStructs({&self, &self});
    CHECK(selfHead == &self && self.pNext == &self);
    // the same structure twice, not next to each other: p -> q -> p, a loop, and p's pNext is q
    VkDevicePrivateDataCreateInfo p2{VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO}, q2{VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO};
    void* pqpHead = LinkExtensionStructs({&p2, &q2, &p2});
    CHECK(pqpHead == &p2 && p2.pNext == &q2 && q2.pNext == &p2);
}

// ------------------------------------------------------------------------------------------------ Step 15

TRACE(step15)
{
    DeviceBuilder builder;                                  // desc: priority 1.0.  requirements: the defaults
    CHECK(builder.Desc().queuePriority == 1.0f && !builder.PhysicalDeviceChosen() && !builder.QueueFamilyChosen());
    CHECK(builder.Requirements().minimumApiVersion == ApiVersion(1u, 3u) && builder.Requirements().needsPresent);
    CHECK(!builder.Requirements().needsCompute && builder.Requirements().requiredSubgroupOps.Empty());
    CHECK(builder.Requirements().requiredExtensions.empty() && builder.Desc().requiredExtensions.empty());
    builder.AddRequiredExtension("VK_KHR_swapchain");      // in both: requirements and desc
    CHECK(builder.Requirements().requiredExtensions == std::vector<std::string>{"VK_KHR_swapchain"});
    CHECK(builder.Desc().requiredExtensions == std::vector<std::string>{"VK_KHR_swapchain"});
    builder.AddOptionalExtension("VK_EXT_memory_budget");  // in desc only
    CHECK(builder.Desc().optionalExtensions == std::vector<std::string>{"VK_EXT_memory_budget"});
    CHECK(builder.Requirements().requiredExtensions.size() == 1u && builder.Desc().requiredExtensions.size() == 1u);
    builder.AddRequiredSubgroupOps(SubgroupOp::Ballot);    // requirements: Ballot
    builder.AddRequiredSubgroupOps(SubgroupOp::Shuffle);   // requirements: Ballot, Shuffle
    CHECK(builder.Requirements().requiredSubgroupOps == (SubgroupOp::Ballot | SubgroupOp::Shuffle));
    WRONG("subgroup_replaced", builder.Requirements().requiredSubgroupOps == SubgroupOps{SubgroupOp::Shuffle});
    builder.SetQueueFamily(2u);                            // desc: family 2, and QueueFamilyChosen() is true
    CHECK(builder.Desc().queueFamilyIndex == 2u && builder.QueueFamilyChosen() && !builder.PhysicalDeviceChosen());
    builder.SetQueuePriority(0.5f);                        // desc: priority 0.5
    CHECK(builder.Desc().queuePriority == 0.5f);
}

TRACE(byhand_step15)
{
    int assertions = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });
    DeviceBuilder c; c.SetQueuePriority(1.5f);
    CHECK(assertions == 1 && c.Desc().queuePriority == 1.0f);
    DeviceBuilder d; d.SetQueuePriority(std::numeric_limits<float>::quiet_NaN());
    CHECK(assertions == 2 && d.Desc().queuePriority == 1.0f);
    WRONG("priority_nan", assertions == 1 && std::isnan(d.Desc().queuePriority));
    {   // 0.0f / 0.0f is a NaN, and every <, <=, >, >= and == with it is false (and != true)
        volatile float zero = 0.0f;
        const float nan = zero / zero;
        CHECK(std::isnan(nan) && !(nan < 0.0f) && !(nan <= 1.0f) && !(nan > 1.0f) && !(nan >= 0.0f) && !(nan == nan) && (nan != nan));
    }
    // the two ends are allowed
    DeviceBuilder e; e.SetQueuePriority(0.0f);
    DeviceBuilder f; f.SetQueuePriority(1.0f);
    CHECK(assertions == 2 && e.Desc().queuePriority == 0.0f && f.Desc().queuePriority == 1.0f);
    // AddExtensionStruct refuses what AppendExtensionStruct refuses
    VkPhysicalDeviceRayQueryFeaturesKHR r{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR}, again{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
    DeviceBuilder g; g.AddExtensionStruct(&r).AddExtensionStruct(&again).AddExtensionStruct(nullptr);
    CHECK(assertions == 4 && g.Desc().extensionStructs.size() == 1u);
    SetAssertHandler(nullptr);
    // the physical device chosen by hand
    const auto fake = reinterpret_cast<VkPhysicalDevice>(uintptr_t{0x1234});
    DeviceBuilder h; h.SetPhysicalDevice(fake);
    CHECK(h.Desc().physicalDevice == fake && h.PhysicalDeviceChosen());
    // SetFeatures replaces all of them
    DeviceFeatures all{}; all.multiview = false; all.timelineSemaphores = true;
    DeviceBuilder k; k.SetMultiview(true).SetFeatures(all);
    CHECK(!k.Desc().features.multiview && k.Desc().features.timelineSemaphores);
    // selection's fields
    DeviceBuilder m; m.SetMinimumApiVersion(ApiVersion{1u, 4u}).SetPresentRequired(false).SetComputeRequired(true);
    CHECK(m.Requirements().minimumApiVersion == ApiVersion(1u, 4u) && !m.Requirements().needsPresent && m.Requirements().needsCompute);
}

// ------------------------------------------------------------------------------------------------ Step 16

TRACE(step16)
{
    DeviceFeatureSet set;                                           // asks for graphics; nothing else
    CHECK(set.NeedsGraphics() && !set.NeedsCompute() && set.Features().empty());
    set.ComputeOperations();                                        // and compute
    CHECK(set.NeedsCompute());
    set.OptionalExtension("VK_EXT_mesh_shader");                    // optional: VK_EXT_mesh_shader
    CHECK(set.OptionalExtensions() == std::vector<std::string>{"VK_EXT_mesh_shader"} && set.RequiredExtensions().empty());
    set.RequireExtension("VK_EXT_mesh_shader");                     // required: VK_EXT_mesh_shader
                                                                    // optional: none
    CHECK(set.RequiredExtensions() == std::vector<std::string>{"VK_EXT_mesh_shader"} && set.OptionalExtensions().empty());
    WRONG("require_leaves_optional", set.OptionalExtensions() == std::vector<std::string>{"VK_EXT_mesh_shader"});
    set.Optional(&VkPhysicalDeviceFeatures::samplerAnisotropy);     // features: [FEATURES_2, 92, optional]
    CHECK(set.Features().size() == 1u && set.Features()[0].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2);
    CHECK(set.Features()[0].offset == 92u && !set.Features()[0].required);
    CHECK(offsetof(VkPhysicalDeviceFeatures2, features) == 16u && offsetof(VkPhysicalDeviceFeatures, samplerAnisotropy) == 76u);
    set.Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16);  // features: [FEATURES_2, 92, optional]
                                                                    //           [VULKAN_1_2_FEATURES, 44, required]
    CHECK(set.Features().size() == 2u && set.Features()[1].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES);
    CHECK(set.Features()[1].offset == 44u && set.Features()[1].required);
    CHECK(offsetof(VkPhysicalDeviceVulkan12Features, shaderFloat16) == 44u);
    set.Require(&VkPhysicalDeviceFeatures::samplerAnisotropy);      // still 2 features; the first now required
    CHECK(set.Features().size() == 2u && set.Features()[0].offset == 92u && set.Features()[0].required);
    WRONG("feature_repeat_kept", set.Features().size() == 3u);
}

TRACE(step16_refused)
{
    DeviceFeatureSet set;                                                                          //~
    int assertions = 0;                                                                            //~
    SetAssertHandler([&](const AssertionInfo&) { ++assertions; });                                 //~
    set.AddFeature(VK_STRUCTURE_TYPE_APPLICATION_INFO, 16u, true);   // assertions 1: no feature structure
    CHECK(assertions == 1 && set.Features().empty());
    set.AddFeature(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 21u, true);
                                                                     // assertions 2: no member starts at 21
    CHECK(assertions == 2 && set.Features().empty());
    WRONG("feature_offset_unchecked", assertions == 1 && set.Features().size() == 1u);
    CHECK(offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShader) == 20u);
    SetAssertHandler(nullptr);                                                                     //~
}

TRACE(byhand_step16)
{
    // the condition is exactly "a feature member"
    std::vector<std::string> conditions;
    SetAssertHandler([&](const AssertionInfo& i) { conditions.emplace_back(i.condition); });
    DeviceFeatureSet bad;
    bad.AddFeature(VK_STRUCTURE_TYPE_APPLICATION_INFO, 16u, true);
    CHECK(conditions.size() == 1u && conditions[0] == "a feature member");
    SetAssertHandler(nullptr);
    // required, then optional: still required. The later asking deciding would make it optional
    DeviceFeatureSet set;
    set.Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16).Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);
    CHECK(set.Features().size() == 1u && set.Features()[0].required);
    WRONG("feature_later_decides", set.Features().size() == 1u && !set.Features()[0].required);
    // an optional extension already required is ignored; one asked twice is listed once
    DeviceFeatureSet e;
    e.RequireExtension("VK_EXT_mesh_shader").OptionalExtension("VK_EXT_mesh_shader").OptionalExtension("VK_KHR_ray_query").OptionalExtension("VK_KHR_ray_query");
    CHECK(e.RequiredExtensions() == std::vector<std::string>{"VK_EXT_mesh_shader"} && e.OptionalExtensions() == std::vector<std::string>{"VK_KHR_ray_query"});
    // required twice: once
    e.RequireExtension("VK_EXT_mesh_shader");
    CHECK(e.RequiredExtensions().size() == 1u);
    // DescriptorIndexing: six, required, Vulkan 1.2, in the header's order; asked again, still six
    DeviceFeatureSet di;
    DeviceFeatureSet& same = di.DescriptorIndexing();
    CHECK(&same == &di && di.Features().size() == 6u);
    const size_t members[] = {
        offsetof(VkPhysicalDeviceVulkan12Features, runtimeDescriptorArray),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingPartiallyBound),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingSampledImageUpdateAfterBind),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingUpdateUnusedWhilePending),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingVariableDescriptorCount),
        offsetof(VkPhysicalDeviceVulkan12Features, shaderSampledImageArrayNonUniformIndexing)};
    for (size_t k = 0; k < 6u; ++k)
        CHECK(di.Features()[k].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES && di.Features()[k].offset == members[k] && di.Features()[k].required);
    di.DescriptorIndexing();
    CHECK(di.Features().size() == 6u);
    // a set made in one line goes on whole, and the two forms return & and &&
    const auto passOn = [](DeviceFeatureSet s) { return s; };
    const DeviceFeatureSet moved = passOn(DeviceFeatureSet{}.ComputeOperations().RequireExtension("VK_EXT_mesh_shader"));
    CHECK(moved.NeedsCompute() && moved.RequiredExtensions().size() == 1u);
    DeviceFeatureSet named;
    static_assert(std::is_same_v<decltype(named.ComputeOperations()), DeviceFeatureSet&>);
    static_assert(std::is_same_v<decltype(DeviceFeatureSet{}.ComputeOperations()), DeviceFeatureSet&&>);
    // the mesh-shader feature: offset 20
    DeviceFeatureSet m; m.Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader);
    CHECK(m.Features()[0].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT && m.Features()[0].offset == 20u);
}

// ------------------------------------------------------------------------------------------------ Step 17

TRACE(step17)
{
    DeviceFeatureSet set;                                                                //~
    set.Optional(&VkPhysicalDeviceFeatures::samplerAnisotropy);                          //~
    set.Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16);                       //~
    set.Require(&VkPhysicalDeviceFeatures::samplerAnisotropy);                           //~
    std::string first = DeviceFeatureSet::NameOf(set.Features()[0]);   // "samplerAnisotropy (Vulkan 1.0)"
    CHECK(first == "samplerAnisotropy (Vulkan 1.0)");
    std::string second = DeviceFeatureSet::NameOf(set.Features()[1]);  // "shaderFloat16 (Vulkan 1.2)"
    CHECK(second == "shaderFloat16 (Vulkan 1.2)");

    FeatureStructures made = DeviceFeatureSet::MakeStructures(set.Features());
                                                    // made: 2 structures, in this order:
                                                    // a VkPhysicalDeviceFeatures2, then a VkPhysicalDeviceVulkan12Features
    CHECK(made.Count() == 2u);
    auto* core = static_cast<VkPhysicalDeviceFeatures2*>(made.Pointers()[0]);
                                                    // core: sType FEATURES_2, pNext null,
                                                    //       features.samplerAnisotropy VK_TRUE, every other member VK_FALSE
    CHECK(core->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 && core->pNext == nullptr && core->features.samplerAnisotropy == VK_TRUE);
    CHECK([&] { VkPhysicalDeviceFeatures e{}; e.samplerAnisotropy = VK_TRUE; return std::memcmp(&core->features, &e, sizeof e) == 0; }());
    void* v12 = made.Find(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES);
                                                    // v12: the second structure; its shaderFloat16 is VK_TRUE
    CHECK(v12 == made.Pointers()[1] && static_cast<VkPhysicalDeviceVulkan12Features*>(v12)->shaderFloat16 == VK_TRUE);
    CHECK(static_cast<VkPhysicalDeviceVulkan12Features*>(v12)->pNext == nullptr);
    void* none = made.Find(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES);   // null: never asked for
    CHECK(none == nullptr);
}

TRACE(byhand_step17)
{
    // the names
    CHECK(DeviceFeatureSet::NameOf({VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 16u, false}) == "taskShader (VK_EXT_mesh_shader)");
    CHECK(offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, taskShader) == 16u);
    CHECK(DeviceFeatureSet::NameOf({VK_STRUCTURE_TYPE_APPLICATION_INFO, 0u, true}) == "unknown feature");
    CHECK(DeviceFeatureSet::NameOf({VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 21u, true}) == "unknown feature");
    // mesh, core, mesh again: two structures, mesh first; one structure per feature would make three
    const FeatureRequest asked[] = {
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 20u, true},
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, 16u + offsetof(VkPhysicalDeviceFeatures, wideLines), true},
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 16u, false},
    };
    const FeatureStructures made = DeviceFeatureSet::MakeStructures(asked);
    CHECK(made.Count() == 2u);
    WRONG("structures_per_feature", made.Count() == 3u
          && static_cast<const VkBaseInStructure*>(made.Pointers()[0])->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT
          && static_cast<const VkBaseInStructure*>(made.Pointers()[2])->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT);
    const auto* mesh = static_cast<const VkPhysicalDeviceMeshShaderFeaturesEXT*>(made.Pointers()[0]);
    CHECK(mesh->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT && mesh->meshShader == VK_TRUE && mesh->taskShader == VK_TRUE);
    CHECK(mesh->multiviewMeshShader == VK_FALSE && sizeof(VkPhysicalDeviceMeshShaderFeaturesEXT) == 40u);
    const auto* second = static_cast<const VkPhysicalDeviceFeatures2*>(made.Pointers()[1]);
    CHECK(second->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 && second->features.wideLines == VK_TRUE);
    CHECK(mesh->pNext == nullptr && second->pNext == nullptr);
    // a request that is no feature is skipped
    const FeatureRequest wrong[] = {
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, 21u, true},
        {VK_STRUCTURE_TYPE_APPLICATION_INFO, 0u, true},
    };
    CHECK(DeviceFeatureSet::MakeStructures(wrong).Count() == 0u);
    WRONG("structures_offset_unchecked", DeviceFeatureSet::MakeStructures(wrong).Count() == 1u);
    {   // its 4 bytes land at 21 to 24: three in meshShader (20 to 23), one in multiviewMeshShader
        const FeatureStructures w = DeviceFeatureSet::MakeStructures(wrong);
        const auto* m = w.Count() ? static_cast<const VkPhysicalDeviceMeshShaderFeaturesEXT*>(w.Pointers()[0]) : nullptr;
        WRONG("structures_offset_unchecked", m != nullptr && m->meshShader == 256u && m->multiviewMeshShader == 0u);
    }
    // an empty list makes nothing
    CHECK(DeviceFeatureSet::MakeStructures({}).Count() == 0u);
}
