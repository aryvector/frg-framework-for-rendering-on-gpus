/**
 * @file    Test06Device.cpp
 * @brief   Lesson 06. Choosing a GPU, and building a pNext chain.
 * @details Devices are described by hand, which is how "reject a GPU without
 *          subgroup ballot" gets tested on a machine that has no such GPU.
 */
#include "TestSupport.hpp"
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Core/Flags.hpp>
#include <Devices/PhysicalDevice.hpp>

#include <limits>

using namespace FRG::Core;
using namespace FRG::Devices;

TEST_SUITE("L06")
{

static DeviceDescription MakeDevice(const char* name, DeviceType type,
                                    ApiVersion api = ApiVersion{1u, 3u})
{
    DeviceDescription device;
    device.name = name;
    device.type = type;
    device.apiVersion = api;
    device.deviceLocalBytes = 8ull << 30;
    device.subgroupSize = 32u;
    device.subgroupOps = SubgroupOp::Basic | SubgroupOp::Vote |
                         SubgroupOp::Arithmetic | SubgroupOp::Ballot;
    device.extensions = {"VK_KHR_swapchain"};
    device.queueFamilies = {QueueFamilyDescription{true, true, true, true, 1u}};
    return device;
}

static DeviceRequirements DefaultRequirements()
{
    DeviceRequirements requirements;
    requirements.minimumApiVersion = ApiVersion{1u, 3u};
    requirements.needsPresent = true;
    requirements.requiredExtensions = {"VK_KHR_swapchain"};
    return requirements;
}

// ----------------------------------------------------------- device scoring

FRG_TEST("A device meeting every requirement is accepted",
         "The ordinary path. Everything else in this file is a way of failing, "
         "so this is the one that says what success looks like.",
         "A verdict needs its queue family and an empty reason, as well as "
         "`suitable`.")
{
    const DeviceVerdict verdict =
        ScoreDevice(MakeDevice("ok", DeviceType::DiscreteGpu), DefaultRequirements());
    CHECK(verdict.suitable);
    CHECK(verdict.rejectReason.empty());
    REQUIRE(verdict.queueFamily.has_value());
    CHECK(*verdict.queueFamily == 0u);
}

FRG_TEST("Every rejection explains itself",
         "An unexplained rejection becomes 'no suitable GPU found' at the top "
         "level, which tells a user nothing they can act on. You will be the "
         "one reading this message at two in the morning.",
         "Set rejectReason at every point you return early, and name the "
         "specific thing that was wrong rather than the category.")
{
    DeviceDescription old = MakeDevice("old", DeviceType::DiscreteGpu, ApiVersion{1u, 1u});
    CHECK_FALSE(ScoreDevice(old, DefaultRequirements()).rejectReason.empty());

    DeviceDescription noExtension = MakeDevice("noext", DeviceType::DiscreteGpu);
    noExtension.extensions.clear();
    CHECK_FALSE(ScoreDevice(noExtension, DefaultRequirements()).rejectReason.empty());

    const DeviceVerdict notVulkan = ScoreDevice(MakeDevice("sc", DeviceType::DiscreteGpu, ApiVersion(1u, 4u, 0u, 1u)),
                                                DefaultRequirements());
    CHECK_FALSE(notVulkan.suitable);                      // a variant-1 version is not Vulkan, however high
    CHECK(notVulkan.rejectReason.find("variant") != std::string::npos);

    DeviceDescription noBallot = MakeDevice("noballot", DeviceType::DiscreteGpu);
    noBallot.subgroupOps = SubgroupOp::Basic | SubgroupOp::Vote;
    DeviceRequirements ballot = DefaultRequirements();
    ballot.requiredSubgroupOps = SubgroupOp::Ballot | SubgroupOp::Basic;
    CHECK_FALSE(ScoreDevice(noBallot, ballot).rejectReason.empty());

    DeviceDescription noPresent = MakeDevice("nopresent", DeviceType::DiscreteGpu);
    noPresent.queueFamilies = {QueueFamilyDescription{true, true, true, false, 1u}};
    CHECK_FALSE(ScoreDevice(noPresent, DefaultRequirements()).rejectReason.empty());
}

FRG_TEST("A device below the required API version is rejected",
         "The engine's floor is Vulkan 1.3 (kApiFloor): it uses dynamic "
         "rendering and synchronization2 as part of the core API, so a 1.2 "
         "device is refused, with the reason.",
         "Check IsVulkan, then compare with ApiVersion's operators from Lesson "
         "05, rather than writing a comparison of your own. Two copies of a rule "
         "are two rules that will eventually disagree.")
{
    DeviceDescription old = MakeDevice("old", DeviceType::DiscreteGpu, ApiVersion{1u, 2u});
    CHECK_FALSE(ScoreDevice(old, DefaultRequirements()).suitable);
}

FRG_TEST("The chosen queue family satisfies every requirement at once",
         "This is the most common real bug in device selection. Code that "
         "finds a graphics family, then separately asks whether the device can "
         "present, passes every other test here and fails on hardware where "
         "those are different families.",
         "Ask each family one combined question instead of asking the device a "
         "series of separate ones.")
{
    DeviceDescription split = MakeDevice("split", DeviceType::DiscreteGpu);
    split.queueFamilies = {
        QueueFamilyDescription{true, false, false, false, 1u},  // graphics, no present
        QueueFamilyDescription{true, true, true, true, 1u},     // both
    };
    const DeviceVerdict verdict = ScoreDevice(split, DefaultRequirements());
    REQUIRE(verdict.suitable);
    REQUIRE(verdict.queueFamily.has_value());
    CHECK(*verdict.queueFamily == 1u);

    DeviceDescription noQueues = MakeDevice("noqueues", DeviceType::DiscreteGpu);
    noQueues.queueFamilies = {
        QueueFamilyDescription{true, true, true, true, 0u},     // can do everything, but has no queue to do it with
        QueueFamilyDescription{true, true, true, true, 1u},
    };
    CHECK(ScoreDevice(noQueues, DefaultRequirements()).queueFamily == std::optional<uint32_t>{1u});

    DeviceDescription computeLater = MakeDevice("computelater", DeviceType::DiscreteGpu);
    computeLater.queueFamilies = {
        QueueFamilyDescription{true, false, true, true, 1u},    // graphics and present, no compute
        QueueFamilyDescription{true, true, true, true, 1u},
    };
    DeviceRequirements compute = DefaultRequirements();
    compute.needsCompute = true;
    CHECK(ScoreDevice(computeLater, compute).queueFamily == std::optional<uint32_t>{1u});

    DeviceDescription two = MakeDevice("two", DeviceType::DiscreteGpu);
    two.queueFamilies = {
        QueueFamilyDescription{true, true, true, true, 1u},     // both do everything: the first is chosen
        QueueFamilyDescription{true, true, true, true, 4u},
    };
    CHECK(ScoreDevice(two, DefaultRequirements()).queueFamily == std::optional<uint32_t>{0u});
}

FRG_TEST("Presentation is only required when the caller asks for it",
         "Headless rendering, compute work and offscreen test harnesses all "
         "need a device that cannot present at all.",
         "The check should be conditional on needsPresent, not unconditional.")
{
    DeviceDescription headless = MakeDevice("headless", DeviceType::DiscreteGpu);
    headless.queueFamilies = {QueueFamilyDescription{true, true, true, false, 1u}};
    DeviceRequirements requirements = DefaultRequirements();
    CHECK_FALSE(ScoreDevice(headless, requirements).suitable);
    requirements.needsPresent = false;
    CHECK(ScoreDevice(headless, requirements).suitable);
}

FRG_TEST("A device missing required subgroup operations is rejected",
         "A device can advertise basic and vote while lacking arithmetic and "
         "ballot. The subgroup lesson needs both, and finding that out at "
         "shader compile time is far too late.",
         "Flags::Contains does the bitmask work. Using == would demand an exact "
         "match and reject any device offering more.")
{
    DeviceDescription limited = MakeDevice("noballot", DeviceType::DiscreteGpu);
    limited.subgroupOps = SubgroupOp::Basic | SubgroupOp::Vote;
    DeviceRequirements requirements = DefaultRequirements();
    requirements.requiredSubgroupOps = SubgroupOp::Arithmetic | SubgroupOp::Ballot;
    CHECK_FALSE(ScoreDevice(limited, requirements).suitable);
    CHECK(ScoreDevice(MakeDevice("full", DeviceType::DiscreteGpu), requirements).suitable);
}

FRG_TEST("Discrete outranks integrated, which outranks a CPU implementation",
         "Given a choice, an application should take the fastest device rather "
         "than whichever the driver happened to enumerate first.",
         "Pick weights per type, then check the ordering holds: discrete, integrated, virtual, CPU, other.")
{
    const DeviceRequirements requirements = DefaultRequirements();
    const int discrete = ScoreDevice(MakeDevice("d", DeviceType::DiscreteGpu), requirements).score;
    const int integrated = ScoreDevice(MakeDevice("i", DeviceType::IntegratedGpu), requirements).score;
    const int virtualGpu = ScoreDevice(MakeDevice("v", DeviceType::VirtualGpu), requirements).score;
    const int cpu = ScoreDevice(MakeDevice("c", DeviceType::Cpu), requirements).score;
    const int other = ScoreDevice(MakeDevice("o", DeviceType::Other), requirements).score;
    CHECK(discrete > integrated);
    CHECK(integrated > virtualGpu);
    CHECK(virtualGpu > cpu);
    CHECK(cpu > other);
}

FRG_TEST("Memory breaks ties but never overturns device type",
         "A 64 GB integrated part is still integrated. If memory can outweigh "
         "the type, your weights encode a rule you did not intend.",
         "Choose magnitudes that hold for every input rather than for the "
         "numbers in this test. What is the largest memory value possible?")
{
    const DeviceRequirements requirements = DefaultRequirements();
    DeviceDescription bigIntegrated = MakeDevice("igpu", DeviceType::IntegratedGpu);
    bigIntegrated.deviceLocalBytes = 64ull << 30;
    DeviceDescription smallDiscrete = MakeDevice("dgpu", DeviceType::DiscreteGpu);
    smallDiscrete.deviceLocalBytes = 1ull << 30;
    CHECK(ScoreDevice(smallDiscrete, requirements).score >
          ScoreDevice(bigIntegrated, requirements).score);

    DeviceDescription bigDiscrete = MakeDevice("big", DeviceType::DiscreteGpu);
    bigDiscrete.deviceLocalBytes = 24ull << 30;
    CHECK(ScoreDevice(bigDiscrete, requirements).score >
          ScoreDevice(smallDiscrete, requirements).score);

    DeviceDescription hugeIntegrated = MakeDevice("huge", DeviceType::IntegratedGpu);
    hugeIntegrated.deviceLocalBytes = 1024ull << 30;      // 1 TiB, counted in whole GiB: 1,024 points
    DeviceDescription noMemoryDiscrete = MakeDevice("none", DeviceType::DiscreteGpu);
    noMemoryDiscrete.deviceLocalBytes = 0u;
    CHECK(ScoreDevice(noMemoryDiscrete, requirements).score >
          ScoreDevice(hugeIntegrated, requirements).score);
}

FRG_TEST("Selection skips unsuitable devices however good they look",
         "An unsuitable device's score is meaningless, so comparing it against "
         "a suitable one lets an unusable GPU win on points.",
         "Check suitability before you compare, not after.")
{
    std::vector<DeviceDescription> devices = {
        MakeDevice("fast-but-old", DeviceType::DiscreteGpu, ApiVersion{1u, 1u}),
        MakeDevice("modest", DeviceType::IntegratedGpu),
    };
    devices[0].deviceLocalBytes = 48ull << 30;
    const auto picked = SelectBestDevice(devices, DefaultRequirements());
    REQUIRE(picked.has_value());
    CHECK(*picked == 1u);
    // A refused device scores 0, so beside a usable device that scores more it loses anyway. The usable device here
    // scores 0 too (no type bonus, no memory): only skipping the refused one, and taking the first usable one whatever
    // its score, picks it.
    std::vector<DeviceDescription> zero = {
        MakeDevice("too-old", DeviceType::DiscreteGpu, ApiVersion{1u, 1u}),
        MakeDevice("usable-but-scores-nothing", DeviceType::Other),
    };
    zero[1].deviceLocalBytes = 0u;
    const auto chosen = SelectBestDevice(zero, DefaultRequirements());
    REQUIRE_MESSAGE(chosen.has_value(), "the usable device was not chosen: the first suitable device is the best so far, "
                                        "whatever its score");
    CHECK_MESSAGE(*chosen == 1u, "the device that was refused was chosen");
}

FRG_TEST("Selection returns nothing when no device qualifies",
         "Failing to find a device is an ordinary outcome, not an exceptional "
         "one. The caller decides what to tell the user.",
         "An empty list should take the same path as a list of unusable "
         "devices.")
{
    const std::vector<DeviceDescription> old = {
        MakeDevice("old", DeviceType::DiscreteGpu, ApiVersion{1u, 0u})};
    CHECK_FALSE(SelectBestDevice(old, DefaultRequirements()).has_value());
    CHECK_FALSE(SelectBestDevice({}, DefaultRequirements()).has_value());
}

FRG_TEST("Ties are broken by lowest index so the choice is reproducible",
         "A user reporting that the wrong GPU is picked sometimes is close to "
         "impossible to debug if selection is not deterministic.",
         "A comparison of >= where > was meant lets a later equal device "
         "displace an earlier one.")
{
    const std::vector<DeviceDescription> devices = {
        MakeDevice("first", DeviceType::DiscreteGpu),
        MakeDevice("second", DeviceType::DiscreteGpu),
    };
    const auto picked = SelectBestDevice(devices, DefaultRequirements());
    REQUIRE(picked.has_value());
    CHECK(*picked == 0u);
}

FRG_TEST("The rejection summary names every candidate",
         "This is the text a user sees when the application will not start. "
         "It should list what was tried and why each one failed.",
         "Straightforward once ScoreDevice is right. Note it lives outside "
         "SelectBestDevice so nothing pays to build it on the happy path.")
{
    const std::vector<DeviceDescription> devices = {
        MakeDevice("alpha", DeviceType::DiscreteGpu, ApiVersion{1u, 0u}),
        MakeDevice("beta", DeviceType::DiscreteGpu),
    };
    const std::string reason = ScoreDevice(devices[0], DefaultRequirements()).rejectReason;
    CHECK_FALSE(reason.empty());
    CHECK(DescribeRejections(devices, DefaultRequirements()) == "alpha: " + reason + "\nbeta: suitable\n");
}

// -------------------------------------------------------------- pNext chain

static ChainNode MakeNode(uint32_t sType)
{
    ChainNode node;
    node.sType = sType;
    node.pNext = reinterpret_cast<void*>(std::uintptr_t{0xDEADBEEF});  // must be overwritten
    return node;
}

FRG_TEST("An empty chain has nothing in it",
         "A chain with no nodes must produce a null head, because that is what "
         "goes into pNext when no features are requested.",
         "Head on an empty container is a null pointer, not a dereference.")
{
    FeatureChain chain;
    CHECK(chain.Head() == nullptr);
    CHECK(chain.Length() == 0u);
}

FRG_TEST("A node joins the chain and terminates it",
         "Vulkan follows pNext until it finds a null. A node carrying a stale "
         "pointer from a previous use sends the driver somewhere arbitrary.",
         "The test deliberately fills pNext with rubbish before handing the "
         "node over. Clearing it is your job, not the caller's.")
{
    FeatureChain chain;
    ChainNode node = MakeNode(1u);
    CHECK(chain.Add(&node));
    CHECK(chain.Head() == &node);
    CHECK(node.pNext == nullptr);
}

FRG_TEST("Nodes link in the order they were added",
         "Two things must be true at once: the chain records the order, and "
         "the nodes' pNext pointers actually thread through in that order. It "
         "is easy to do the bookkeeping and forget the linking.",
         "After adding a node, something has to point at it.")
{
    FeatureChain chain;
    ChainNode a = MakeNode(1u), b = MakeNode(2u), c = MakeNode(3u);
    chain.Add(&a); chain.Add(&b); chain.Add(&c);
    CHECK(chain.Length() == 3u);
    CHECK(chain.Head() == &a);
    CHECK(a.pNext == &b);
    CHECK(b.pNext == &c);
    CHECK(c.pNext == nullptr);
}

FRG_TEST("Adding nothing is allowed and does nothing",
         "This lets a caller write Add(wanted ? &features : nullptr) without a "
         "branch, which is why it returns false rather than throwing.",
         "Handle the null before you touch anything else.")
{
    FeatureChain chain;
    ChainNode node = MakeNode(1u);
    chain.Add(&node);
    CHECK_FALSE(chain.Add(nullptr));
    CHECK(chain.Length() == 1u);
}

FRG_TEST("A duplicate sType is refused and nothing is modified",
         "The specification forbids one sType twice in a chain, and what a "
         "driver does with one is undefined.",
         "Note the words 'nothing is modified'. If you relink before checking, "
         "you have already changed the previous tail by the time you refuse.")
{
    FeatureChain chain;
    ChainNode first = MakeNode(7u), second = MakeNode(7u);
    CHECK(chain.Add(&first));
    CHECK_FALSE(chain.Add(&second));
    CHECK(chain.Length() == 1u);
    CHECK(first.pNext == nullptr);
}

FRG_TEST("Resetting unlinks the nodes as well as forgetting them",
         "The chain never owned the nodes, so they outlive it. One left "
         "pointing at another will still be pointing there when it is used in "
         "the next create call.",
         "Walk what you have before you clear it.")
{
    FeatureChain chain;
    ChainNode a = MakeNode(1u), b = MakeNode(2u);
    chain.Add(&a); chain.Add(&b);
    chain.Reset();
    CHECK(chain.Length() == 0u);
    CHECK(chain.Head() == nullptr);
    CHECK(a.pNext == nullptr);
    CHECK(b.pNext == nullptr);
}

FRG_TEST("Walking the chain by pointer visits every node exactly once",
         "This is what the driver does: it follows pNext until a null. In a chain "
         "with a cycle it never reaches one.",
         "Passes as soon as the linking is right. The guard inside the loop "
         "turns an infinite spin into a readable failure.")
{
    FeatureChain chain;
    ChainNode a = MakeNode(1u), b = MakeNode(2u), c = MakeNode(3u);
    chain.Add(&a); chain.Add(&b); chain.Add(&c);
    size_t visited = 0u;
    for (const ChainNode* node = chain.Head(); node != nullptr;
         node = static_cast<const ChainNode*>(node->pNext)) {
        ++visited;
        REQUIRE(visited <= 3u);
    }
    CHECK(visited == 3u);
}

FRG_TEST("Feature structures are gated on the device's version",
         "Chaining a structure the device's version does not know about breaks "
         "a rule of the specification: every structure in a pNext chain must be "
         "defined by a supported core version or an enabled extension. What a "
         "driver does with such a structure is not defined: what it asks for may "
         "be silently off.",
         "IsVulkan, then the version compared with the version that added the "
         "structure: 1.2 for Vulkan11Features and Vulkan12Features (both arrived "
         "with 1.2), 1.3 for Vulkan13Features.")
{
    CHECK(CanChainVulkan11Features(ApiVersion{1u, 2u}));          // the Vulkan11Features structure came with 1.2
    CHECK_FALSE(CanChainVulkan11Features(ApiVersion{1u, 1u}));
    CHECK_FALSE(CanChainVulkan11Features(ApiVersion{1u, 3u, 0u, 1u}));   // not Vulkan at all
    CHECK(CanChainVulkan12Features(ApiVersion{1u, 2u}));
    CHECK_FALSE(CanChainVulkan12Features(ApiVersion{1u, 1u}));
    CHECK_FALSE(CanChainVulkan12Features(ApiVersion{1u, 3u, 0u, 1u}));
    CHECK(CanChainVulkan13Features(ApiVersion{1u, 3u, 275u}));
    CHECK(CanChainVulkan13Features(ApiVersion{1u, 4u}));
    CHECK_FALSE(CanChainVulkan13Features(ApiVersion{1u, 2u}));
    CHECK_FALSE(CanChainVulkan13Features(ApiVersion{1u, 3u, 0u, 1u}));
}


// ---- Flags: the type-safe bitmask SubgroupOps is built on -----------------
// Its header asks you to implement it; these tests check every promise it makes,
// rather than only the two operations SubgroupOps happens to use above.
namespace
{
enum class TestBit : uint32_t { A = 1u, B = 2u, C = 4u };
using TestBits = FRG::Core::Flags<TestBit>;
} // namespace

FRG_TEST("Flags: Contains means every bit",
         "A device that supports ballot and shuffle does not support 'ballot, "
         "shuffle and clustered'. Contains answers 'are ALL of these set', and the "
         "easy mistake is to answer 'is ANY of them set' instead.",
         "(mask_ & other.mask_) == other.mask_.")
{
    const TestBits ab = TestBits{TestBit::A} | TestBits{TestBit::B};
    CHECK(ab.Contains(TestBits{TestBit::A}));
    CHECK(ab.Contains(ab));
    CHECK_FALSE(ab.Contains(TestBits{TestBit::A} | TestBits{TestBit::C}));
}

FRG_TEST("Flags: Intersects means any bit",
         "The other half of the same pair: 'is at least one of these set'. "
         "Implemented as Contains, it refuses a device that supports some of what "
         "you could use.",
         "(mask_ & other.mask_) != 0.")
{
    const TestBits ab = TestBits{TestBit::A} | TestBits{TestBit::B};
    CHECK(ab.Intersects(TestBits{TestBit::B} | TestBits{TestBit::C}));
    CHECK_FALSE(TestBits{TestBit::A}.Intersects(TestBits{TestBit::C}));
}

FRG_TEST("Flags: empty means no bits",
         "A default-constructed set, and a set built from mask 0, are empty; a "
         "set with one bit is not.",
         "mask_ == 0.")
{
    CHECK(TestBits{}.Empty());
    CHECK(TestBits::FromMask(0u).Empty());
    CHECK_FALSE(TestBits{TestBit::C}.Empty());
}

FRG_TEST("Flags: the mask round-trips",
         "FromMask takes the raw bits Vulkan hands you; Mask gives them back to "
         "pass to Vulkan. Anything lost in between is a feature silently dropped.",
         "FromMask stores the mask as given.")
{
    CHECK(TestBits::FromMask(5u).Mask() == 5u);
    CHECK((TestBits{TestBit::A} | TestBits{TestBit::C}).Mask() == 5u);
}

FRG_TEST("Flags: |= adds bits and &= keeps only shared ones",
         "The compound forms are where a copy-and-paste slip hides: |= written as "
         "an assignment, or &= as |=.",
         "mask_ |= other.mask_; and mask_ &= other.mask_; each returning *this.")
{
    TestBits f{TestBit::A};
    f |= TestBits{TestBit::B};
    CHECK(f.Mask() == 3u);
    f &= TestBits{TestBit::B} | TestBits{TestBit::C};
    CHECK(f.Mask() == 2u);
}

FRG_TEST("Flags: a set combines with a single bit, either way round",
         "Writing 'ops | SubgroupOp::Ballot' or 'SubgroupOp::Ballot | ops' should "
         "both work and mean the same thing, and '& bit' should test one bit.",
         "The mixed operators wrap the bit in a Flags and use the set operators.")
{
    const TestBits a{TestBit::A};
    CHECK((a | TestBit::B).Mask() == 3u);
    CHECK((TestBit::B | a).Mask() == 3u);
    CHECK(((a | TestBit::B) & TestBit::B).Mask() == 2u);
}

FRG_TEST("A device builder starts from the defaults, having chosen nothing",
         "An empty builder describes the same device an empty DeviceDesc does, asks what empty "
         "DeviceRequirements ask, and has chosen no GPU and no queue family — Build will select both.",
         "Default-construct both structures; the two chosen flags start false.")
{
    const DeviceBuilder b;
    const DeviceDesc plain;
    CHECK(b.Desc().queueFamilyIndex == plain.queueFamilyIndex);
    CHECK(b.Desc().queuePriority == 1.0f);
    CHECK(b.Desc().features.dynamicRendering == plain.features.dynamicRendering);
    CHECK(b.Requirements().minimumApiVersion == DeviceRequirements{}.minimumApiVersion);
    CHECK(b.Requirements().needsPresent == DeviceRequirements{}.needsPresent);
    CHECK_FALSE(b.PhysicalDeviceChosen());
    CHECK_FALSE(b.QueueFamilyChosen());
}

FRG_TEST("A required extension is required by selection and enabled by creation",
         "One call, two effects: a GPU without it is not chosen, and the device created has it on. Kept in "
         "one place, the two can never disagree. An optional one is only enabled, if present.",
         "Push a required name onto both lists; an optional one onto the description's alone.")
{
    const auto b = DeviceBuilder().AddRequiredExtension("VK_KHR_swapchain").AddOptionalExtension("VK_EXT_memory_budget");
    CHECK(b.Requirements().requiredExtensions == std::vector<std::string>{"VK_KHR_swapchain"});
    CHECK(b.Desc().requiredExtensions == std::vector<std::string>{"VK_KHR_swapchain"});
    CHECK(b.Desc().optionalExtensions == std::vector<std::string>{"VK_EXT_memory_budget"});
}

FRG_TEST("Every feature setter lands in its field; SetFeatures sets them all",
         "Seven engine features, each with a readable setter, and one call for all of them from a structure.",
         "One assignment per setter.")
{
    const auto b = DeviceBuilder().SetDynamicRendering(false).SetSynchronization2(false).SetTimelineSemaphores(true)
        .SetBufferDeviceAddress(true).SetShaderFloat16(true).SetViewportIndexFromVertex(true).SetMultiview(true);
    const DeviceFeatures& f = b.Desc().features;
    CHECK_FALSE(f.dynamicRendering);
    CHECK_FALSE(f.synchronization2);
    CHECK(f.timelineSemaphores);
    CHECK(f.bufferDeviceAddress);
    CHECK(f.shaderFloat16);
    CHECK(f.viewportIndexFromVertex);
    CHECK(f.multiview);
    DeviceFeatures all{}; all.multiview = false; all.timelineSemaphores = true;
    const auto c = DeviceBuilder().SetMultiview(true).SetFeatures(all);
    CHECK_FALSE(c.Desc().features.multiview);
    CHECK(c.Desc().features.timelineSemaphores);
}

FRG_TEST("Selection requirements land where selection reads them",
         "The version, presentation, compute and subgroup operations a GPU must have. Subgroup operations "
         "accumulate, so each part of a program can add what it needs.",
         "Set the requirement fields; OR the subgroup operations.")
{
    const auto b = DeviceBuilder().SetMinimumApiVersion(ApiVersion{1, 3, 0}).SetPresentRequired(false).SetComputeRequired(true)
        .AddRequiredSubgroupOps(SubgroupOp::Ballot).AddRequiredSubgroupOps(SubgroupOp::Shuffle);
    const DeviceRequirements& r = b.Requirements();
    CHECK(r.minimumApiVersion == ApiVersion{1, 3, 0});
    CHECK_FALSE(r.needsPresent);
    CHECK(r.needsCompute);
    CHECK(r.requiredSubgroupOps.Contains(SubgroupOp::Ballot | SubgroupOp::Shuffle));
}

FRG_TEST("Your own GPU and queue family are used as given",
         "A tool that must run on one particular GPU names it; Build then does not select. The same for the "
         "queue family. A priority outside 0 to 1, or not a number at all, is not a Vulkan priority: a bug.",
         "Store them and remember they were chosen; FRG_ASSERT on the priority, and keep the old one. Every "
         "comparison with a NaN is false: write the check so that false means refused.")
{
    const auto fake = reinterpret_cast<VkPhysicalDevice>(uintptr_t{0x1234});
    const auto b = DeviceBuilder().SetPhysicalDevice(fake).SetQueueFamily(2u).SetQueuePriority(0.5f);
    CHECK(b.Desc().physicalDevice == fake);
    CHECK(b.PhysicalDeviceChosen());
    CHECK(b.Desc().queueFamilyIndex == 2u);
    CHECK(b.QueueFamilyChosen());
    CHECK(b.Desc().queuePriority == 0.5f);
    FRG::Test::ExpectAssertions expect;
    const auto c = DeviceBuilder().SetQueuePriority(1.5f);
    CHECK(expect.Count() == 1);
    CHECK(c.Desc().queuePriority == 1.0f);
    const auto d = DeviceBuilder().SetQueuePriority(std::numeric_limits<float>::quiet_NaN());   // not a number: not 0 to 1
    CHECK(expect.Count() == 2);
    CHECK(d.Desc().queuePriority == 1.0f);
}

FRG_TEST("Device extension structures chain in order, each type once",
         "A feature structure the engine has no setter for — ray queries, say — chained after the engine's "
         "own. The same type twice, or null, is a bug.",
         "As the instance builder: keep them in order; FRG_ASSERT on a repeated sType or null.")
{
    VkPhysicalDeviceRayQueryFeaturesKHR rayQuery{};                 rayQuery.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR structures{};  structures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
    VkPhysicalDeviceRayQueryFeaturesKHR again{};                    again.sType = rayQuery.sType;
    FRG::Test::ExpectAssertions expect;
    const auto b = DeviceBuilder().AddExtensionStruct(&rayQuery).AddExtensionStruct(&structures).AddExtensionStruct(&again).AddExtensionStruct(nullptr);
    REQUIRE(b.Desc().extensionStructs.size() == 2u);
    CHECK(b.Desc().extensionStructs[0] == &rayQuery);
    CHECK(b.Desc().extensionStructs[1] == &structures);
    CHECK(expect.Count() == 2);
}

FRG_TEST("Extension structures are appended once each, and linked in order",
         "Every builder chains structures of yours. Appending refuses null and a repeated type; linking sets "
         "each pNext to the next and the last to whatever the chain continues into.",
         "Append: assert and return on null or a type already there. Link: walk the list backwards.")
{
    VkPhysicalDeviceRayQueryFeaturesKHR a{};  a.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR b{};  b.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
    VkPhysicalDeviceRayQueryFeaturesKHR again{};  again.sType = a.sType;
    std::vector<void*> list;
    FRG::Test::ExpectAssertions expect;
    AppendExtensionStruct(list, &a); AppendExtensionStruct(list, &b); AppendExtensionStruct(list, &again); AppendExtensionStruct(list, nullptr); AppendExtensionStruct(list, &a);
    CHECK(expect.Count() == 3);
    REQUIRE(list.size() == 2u);
    VkPhysicalDeviceFeatures2 tail{};  tail.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    CHECK(LinkExtensionStructs(list, &tail) == &a);
    CHECK(a.pNext == &b);
    CHECK(b.pNext == &tail);
    CHECK(LinkExtensionStructs({}, &tail) == &tail);
    CHECK(LinkExtensionStructs({}) == nullptr);
}

FRG_TEST("A type Vulkan allows more than once is appended more than once",
         "VkDevicePrivateDataCreateInfo may appear several times in a "
         "VkDeviceCreateInfo chain, so that each part of a program can reserve "
         "private data slots of its own; the registry says which types may "
         "repeat, and MayRepeatInChain knows them.",
         "Refuse a repeated sType only when MayRepeatInChain(type) is false; always refuse the same pointer.")
{
    VkDevicePrivateDataCreateInfo a{};  a.sType = VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO;
    VkDevicePrivateDataCreateInfo b{};  b.sType = VK_STRUCTURE_TYPE_DEVICE_PRIVATE_DATA_CREATE_INFO;
    std::vector<void*> list;
    FRG::Test::ExpectAssertions expect;
    AppendExtensionStruct(list, &a); AppendExtensionStruct(list, &b); AppendExtensionStruct(list, &b);
    CHECK(expect.Count() == 1);                         // only the same structure added again
    REQUIRE(list.size() == 2u);
    CHECK(list[0] == &a);
    CHECK(list[1] == &b);
}

FRG_TEST("A feature set asks for graphics, and keeps each extension once",
         "An app says once what it needs of a GPU; saying it twice, or as optional and then as required, must not "
         "enable an extension twice or leave a required one optional.",
         "Required removes the name from the optional list; optional adds it only if neither list has it.")
{
    DeviceFeatureSet set;
    CHECK(set.NeedsGraphics());
    CHECK_FALSE(set.NeedsCompute());
    set.ComputeOperations();
    CHECK(set.NeedsCompute());
    set.OptionalExtension("VK_EXT_mesh_shader").RequireExtension("VK_EXT_mesh_shader").RequireExtension("VK_EXT_mesh_shader");
    set.OptionalExtension("VK_EXT_mesh_shader").OptionalExtension("VK_KHR_ray_query").OptionalExtension("VK_KHR_ray_query");
    CHECK(set.RequiredExtensions() == std::vector<std::string>{"VK_EXT_mesh_shader"});
    CHECK(set.OptionalExtensions() == std::vector<std::string>{"VK_KHR_ray_query"});
}

FRG_TEST("A set asked of in the line that makes it is moved on, not copied",
         "A set cannot be copied: it owns its structures. A named set goes to CreateDevice with std::move. A set made "
         "and asked of in one line, `CreateDevice(DeviceFeatureSet{}.ComputeOperations())`, must arrive as itself.",
         "The header declares the four asking functions with &, for a named set; write your definitions with the same "
         "&. The && forms, for a set made in the same line, are given: they call yours and return the set to move from.")
{
    const auto passOn = [](DeviceFeatureSet set) { return set; };   // takes it by value, as CreateDevice does
    const DeviceFeatureSet set = passOn(DeviceFeatureSet{}.ComputeOperations().RequireExtension("VK_EXT_mesh_shader")
                                            .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader));
    CHECK(set.NeedsCompute());
    CHECK(set.RequiredExtensions() == std::vector<std::string>{"VK_EXT_mesh_shader"});
    CHECK(set.Features().size() == 1u);
    DeviceFeatureSet named;
    static_assert(std::is_same_v<decltype(named.ComputeOperations()), DeviceFeatureSet&>);
    static_assert(std::is_same_v<decltype(DeviceFeatureSet{}.ComputeOperations()), DeviceFeatureSet&&>);
}

FRG_TEST("DescriptorIndexing requires the six Vulkan 1.2 features a bindless table needs",
         "An app's device for a BindlessTable (Lesson 42) needs six features of descriptor indexing; one call asks for "
         "them all, so none is forgotten, and in the line that makes the set too.",
         "Six Require calls, one per member of VkPhysicalDeviceVulkan12Features, in the header's order; return the set.")
{
    DeviceFeatureSet set;
    DeviceFeatureSet& same = set.DescriptorIndexing();
    CHECK(&same == &set);
    const size_t members[] = {
        offsetof(VkPhysicalDeviceVulkan12Features, runtimeDescriptorArray),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingPartiallyBound),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingSampledImageUpdateAfterBind),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingUpdateUnusedWhilePending),
        offsetof(VkPhysicalDeviceVulkan12Features, descriptorBindingVariableDescriptorCount),
        offsetof(VkPhysicalDeviceVulkan12Features, shaderSampledImageArrayNonUniformIndexing),
    };
    REQUIRE(set.Features().size() == 6u);
    for (size_t k = 0; k < 6u; ++k)
    {
        CHECK(set.Features()[k].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES);
        CHECK_MESSAGE(set.Features()[k].offset == members[k], "feature " << k << " is at offset " << set.Features()[k].offset);
        CHECK(set.Features()[k].required);
    }
    set.DescriptorIndexing();   // asked twice: still six
    CHECK(set.Features().size() == 6u);
    const auto passOn = [](DeviceFeatureSet s) { return s; };
    CHECK(passOn(DeviceFeatureSet{}.DescriptorIndexing()).Features().size() == 6u);
    static_assert(std::is_same_v<decltype(DeviceFeatureSet{}.DescriptorIndexing()), DeviceFeatureSet&&>);
}

FRG_TEST("A feature is its structure's type and its member's offset",
         "&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader says both which structure to chain and which VkBool32 "
         "in it to set. Vulkan 1.0's features have no structure type: they ride in VkPhysicalDeviceFeatures2.",
         "kFeatureSType<S> gives the type; the member's offset is its address minus the structure's. For "
         "VkPhysicalDeviceFeatures, add offsetof(VkPhysicalDeviceFeatures2, features).")
{
    DeviceFeatureSet set;
    set.Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
       .Require(&VkPhysicalDeviceFeatures::samplerAnisotropy)
       .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);
    REQUIRE(set.Features().size() == 3u);
    CHECK(set.Features()[0].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT);
    CHECK(set.Features()[0].offset == offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShader));
    CHECK(set.Features()[0].required);
    CHECK(set.Features()[1].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2);
    CHECK(set.Features()[1].offset == offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, samplerAnisotropy));
    CHECK(set.Features()[2].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES);
    CHECK(set.Features()[2].offset == offsetof(VkPhysicalDeviceVulkan12Features, shaderFloat16));
    CHECK_FALSE(set.Features()[2].required);
}

FRG_TEST("A feature asked for twice is kept once, required if either asking was",
         "Two parts of an app may both ask for samplerAnisotropy, one needing it, one merely liking it: the device "
         "must have it, and it appears once.",
         "Look for the same type and offset first; if found, OR the required flag in and stop.")
{
    DeviceFeatureSet set;
    set.Optional(&VkPhysicalDeviceFeatures::samplerAnisotropy)
       .Require(&VkPhysicalDeviceVulkan12Features::shaderFloat16)
       .Require(&VkPhysicalDeviceFeatures::samplerAnisotropy)
       .Optional(&VkPhysicalDeviceVulkan12Features::shaderFloat16);
    REQUIRE(set.Features().size() == 2u);
    CHECK(set.Features()[0].sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2);
    CHECK(set.Features()[0].required);
    CHECK(set.Features()[1].required);
}

FRG_TEST("A structure type or offset that is not a feature is a bug",
         "Only code can name a feature by number, so a wrong one is a programmer's mistake: an assertion, not an error.",
         "Find the structure in kFeatureStructs and the offset among its members; if either is missing, "
         "AssertionFailed(\"a feature member\", ...) and add nothing.")
{
    FRG::Test::ExpectAssertions expect;
    DeviceFeatureSet set;
    set.AddFeature(VK_STRUCTURE_TYPE_APPLICATION_INFO, 16u, true);
    set.AddFeature(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShader) + 1u, true);
    CHECK(expect.fired.size() == 2u);
    for (const auto& f : expect.fired) CHECK(f.condition == "a feature member");
    CHECK(set.Features().empty());
}

FRG_TEST("A feature has a name a person can read",
         "\"lacks: feature 39 of Vulkan 1.2\" sends a person to the specification to count; \"shaderFloat16 "
         "(Vulkan 1.2)\" does not.",
         "The member's name from kFeatureStructs, then in brackets \"Vulkan \" and the version, or the extension.")
{
    CHECK(DeviceFeatureSet::NameOf({VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
                                    offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, samplerAnisotropy), true})
          == "samplerAnisotropy (Vulkan 1.0)");
    CHECK(DeviceFeatureSet::NameOf({VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, offsetof(VkPhysicalDeviceVulkan12Features, shaderFloat16), true})
          == "shaderFloat16 (Vulkan 1.2)");
    CHECK(DeviceFeatureSet::NameOf({VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, taskShader), false})
          == "taskShader (VK_EXT_mesh_shader)");
    CHECK(DeviceFeatureSet::NameOf({VK_STRUCTURE_TYPE_APPLICATION_INFO, 0u, true}) == "unknown feature");
}

FRG_TEST("The structures enable exactly what was asked, one per type, in the order asked",
         "What reaches vkCreateDevice: a feature left out is a feature the shaders cannot use, and one set by "
         "mistake is a feature the GPU may not have.",
         "One zeroed structure per type, made the first time the type appears; its sType set; then each member's "
         "VkBool32 at its offset set to VK_TRUE. A request whose type or offset is not a feature's is skipped.")
{
    const FeatureRequest asked[] = {
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShader), true},
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, wideLines), true},
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, taskShader), false},
    };
    const FeatureStructures made = DeviceFeatureSet::MakeStructures(asked);
    REQUIRE(made.Count() == 2u);
    const std::vector<void*> order = made.Pointers();
    const auto* mesh = static_cast<const VkPhysicalDeviceMeshShaderFeaturesEXT*>(order[0]);
    const auto* core = static_cast<const VkPhysicalDeviceFeatures2*>(order[1]);
    CHECK(mesh->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT);
    CHECK(mesh->pNext == nullptr);
    CHECK(mesh->meshShader == VK_TRUE);
    CHECK(mesh->taskShader == VK_TRUE);
    CHECK(mesh->multiviewMeshShader == VK_FALSE);
    CHECK(mesh->primitiveFragmentShadingRateMeshShader == VK_FALSE);
    CHECK(mesh->meshShaderQueries == VK_FALSE);
    CHECK(core->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2);
    CHECK(core->pNext == nullptr);
    CHECK(core->features.wideLines == VK_TRUE);
    CHECK(core->features.largePoints == VK_FALSE);
    CHECK(core->features.robustBufferAccess == VK_FALSE);
    CHECK(made.Find(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) == order[1]);
    CHECK(made.Find(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES) == nullptr);
    // A request that is no feature is skipped: an offset where no member starts, or a type that is no feature
    // structure. Written anyway, VK_TRUE would land in another member's bytes, or past the end of the block.
    const FeatureRequest wrong[] = {
        {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT, offsetof(VkPhysicalDeviceMeshShaderFeaturesEXT, meshShader) + 1u, true},
        {VK_STRUCTURE_TYPE_APPLICATION_INFO, 0u, true},
    };
    CHECK_MESSAGE(DeviceFeatureSet::MakeStructures(wrong).Count() == 0u,
                  "a request that is no feature made a structure: check its offset against the structure's members too");
}

} // TEST_SUITE
