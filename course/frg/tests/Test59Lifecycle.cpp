/**
 * @file    Test59Lifecycle.cpp
 * @brief   Lesson 59: a command buffer's lifecycle, choosing queue families, the create-infos and builders of pools,
 *          fences, semaphores and submissions, and timeline semaphores on the GPU.
 *
 * @details The lifecycle and the family choices are pure logic, tested with made-up states and made-up devices: the
 *          course's GPU has one queue family, so a choice between families can only be tested that way here.
 */
#include "GpuKit.hpp"
#include <Core/Log.hpp>
#include <Sync/Sync.hpp>
#include <algorithm>
#include <chrono>
#include <thread>
#include <cstring>
#include "TestSupport.hpp"
#include <Commands/Command.hpp>
#include <Devices/DeviceFeatureSet.hpp>
#include <Devices/Queues.hpp>
#include <Sync/Sync.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;

TEST_SUITE("L59")
{

using S = RecordingState;

FRG_TEST("The ordinary life is begin, end, submit, and back to executable",
         "Allocated, a buffer is initial; begun, recording; ended, executable; submitted, pending. When its execution "
         "completes it is executable again, and can be submitted again without being recorded again.",
         "Initial to Recording, Recording to Executable, Executable to Pending, and Pending to Executable: the "
         "specification's completion, not Initial.")
{
    CHECK(IsLegalTransition(S::Initial, S::Recording));
    CHECK(IsLegalTransition(S::Recording, S::Executable));
    CHECK(IsLegalTransition(S::Executable, S::Pending));
    CHECK_MESSAGE(IsLegalTransition(S::Pending, S::Executable), "a buffer whose execution completed is executable again");
}

FRG_TEST("A one-time buffer becomes invalid when it completes, and only a reset brings it back",
         "A buffer begun with ONE_TIME_SUBMIT is invalid once it has run: submitted again, the validation layer reports "
         "it (Lesson 59 measured it). An invalid buffer can only be reset or freed.",
         "Pending to Invalid is legal; from Invalid, only Initial.")
{
    CHECK(IsLegalTransition(S::Pending, S::Invalid));
    CHECK(IsLegalTransition(S::Invalid, S::Initial));
    CHECK_FALSE(IsLegalTransition(S::Invalid, S::Recording));
    CHECK_FALSE(IsLegalTransition(S::Invalid, S::Executable));
    CHECK_FALSE(IsLegalTransition(S::Invalid, S::Pending));
}

FRG_TEST("A buffer that is recording or recorded cannot simply begin again",
         "A second Begin while recording is invalid (VUID-vkBeginCommandBuffer-commandBuffer-00049). Begin on an "
         "executable buffer resets it only when its pool was made with RESET_COMMAND_BUFFER; the engine always resets "
         "first, so its lifecycle has no such edge.",
         "Only Initial may become Recording.")
{
    CHECK_FALSE(IsLegalTransition(S::Recording, S::Recording));
    CHECK_FALSE(IsLegalTransition(S::Executable, S::Recording));
}

FRG_TEST("Only an ended buffer is submitted",
         "A buffer still recording, or never begun, is not ready to run. The course's driver ran one anyway when the "
         "layer let the call through; the validation layer called it VUID-vkQueueSubmit2-commandBuffer-03874.",
         "Only Executable may become Pending.")
{
    CHECK_FALSE(IsLegalTransition(S::Initial, S::Pending));
    CHECK_FALSE(IsLegalTransition(S::Recording, S::Pending));
}

FRG_TEST("Only its completion takes a buffer out of pending",
         "The GPU may be reading it. Reset, begun or submitted again while pending, each is invalid, and the course's "
         "driver returned VK_SUCCESS to all three when the layer let the calls through: only the layer said so.",
         "From Pending, only Executable and Invalid. Pending to Pending is a SIMULTANEOUS_USE buffer's, which the "
         "engine does not track.")
{
    CHECK_FALSE(IsLegalTransition(S::Pending, S::Initial));
    CHECK_FALSE(IsLegalTransition(S::Pending, S::Recording));
    CHECK_FALSE(IsLegalTransition(S::Pending, S::Pending));
}

FRG_TEST("A reset is allowed from every state but pending",
         "Resetting discards what was recorded and makes the buffer initial, whatever it was: recording, executable, "
         "invalid, or initial already. Only a pending one is refused.",
         "Any state but Pending may become Initial.")
{
    CHECK(IsLegalTransition(S::Initial, S::Initial));
    CHECK(IsLegalTransition(S::Recording, S::Initial));
    CHECK(IsLegalTransition(S::Executable, S::Initial));
    CHECK(IsLegalTransition(S::Invalid, S::Initial));
}

FRG_TEST("Only a buffer with something recorded can become invalid",
         "A buffer becomes invalid when something it may access is destroyed or freed. An initial buffer has recorded "
         "nothing: the specification lets it only begin, or be freed.",
         "Recording and Executable may become Invalid; Initial may not, and Initial does not become Executable either.")
{
    CHECK(IsLegalTransition(S::Recording, S::Invalid));
    CHECK(IsLegalTransition(S::Executable, S::Invalid));
    CHECK_FALSE(IsLegalTransition(S::Initial, S::Invalid));
    CHECK_FALSE(IsLegalTransition(S::Initial, S::Executable));
}

FRG_TEST("A timeline wait below the current value is already satisfied",
         "Timelines only rise, so anything in the past completes immediately. "
         "This is what lets several consumers wait on one producer without "
         "coordinating.",
         "waitingFor <= current is enough on its own.")
{
    CHECK(TimelineWaitIsSatisfiable(10u, 5u, 10u));
    CHECK(TimelineWaitIsSatisfiable(10u, 10u, 10u));
}

FRG_TEST("A wait beyond anything queued can never complete",
         "The wait hangs for ever and names nothing — no error, no timeout in "
         "the default case, just a frozen application. Detecting it before "
         "waiting turns a hang into a message.",
         "waitingFor above both current and highestQueued means no submitted "
         "signal will reach it.")
{
    CHECK_FALSE(TimelineWaitIsSatisfiable(10u, 25u, 20u));
    CHECK(TimelineWaitIsSatisfiable(10u, 20u, 20u));
}

// ---------------------------------------------------------------------------
//  Queue families. Made-up devices are how a choice between families is tested on a GPU that has one family.
// ---------------------------------------------------------------------------
namespace
{
/// A made-up device with three families: one that does everything, one of compute and transfer, one of transfer only.
std::vector<QueueFamily> Discrete()
{
    return {
        {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true},
        {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 2u, false},
        {2u, VK_QUEUE_TRANSFER_BIT, 1u, false},
    };
}

/// A made-up device with one family that does everything, as the course's GPU has.
std::vector<QueueFamily> Integrated()
{
    return {
        {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true},
    };
}
} // namespace

FRG_TEST("A dedicated compute family is preferred over the graphics one",
         "A compute family without GRAPHICS has queues of its own, apart from "
         "the graphics family's, so its work can run while the frame is drawn: "
         "what async compute is for.",
         "Scan for COMPUTE without GRAPHICS first. Only then fall back.")
{
    CHECK(FindAsyncComputeFamily(Discrete()) == 1u);
}

FRG_TEST("With no dedicated family, compute falls back rather than failing",
         "A device with no family of compute alone may still have compute, in "
         "its graphics family. Refusing it would refuse work the device can do.",
         "Fall back to any COMPUTE family. Returning the index rather than a "
         "bool is what lets the caller notice it got the graphics one.")
{
    CHECK(FindAsyncComputeFamily(Integrated()) == 0u);
}

FRG_TEST("With no compute family at all, there is no answer",
         "The specification promises a family with graphics and compute on at least one device of an implementation, not "
         "on every device. A family index that does not exist is worse than none.",
         "When no family has COMPUTE, std::nullopt.")
{
    const std::vector<QueueFamily> graphicsOnly{{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
    CHECK_FALSE(FindAsyncComputeFamily(graphicsOnly).has_value());
    CHECK_FALSE(FindAsyncComputeFamily({}).has_value());
}

FRG_TEST("A dedicated transfer family is preferred",
         "A family with TRANSFER and neither GRAPHICS nor COMPUTE has queues "
         "that take nothing but copies: uploads there leave the frame's queue "
         "to the frame.",
         "TRANSFER set, GRAPHICS and COMPUTE both clear.")
{
    CHECK(FindTransferFamily(Discrete()) == 2u);
    CHECK(FindTransferFamily(Integrated()) == 0u);
}

FRG_TEST("Any graphics or compute family can transfer, whether it says so or not",
         "Every command a transfer queue takes, a graphics or compute queue takes too, and the specification makes "
         "reporting TRANSFER for such a family optional. A search for the bit alone misses it.",
         "The fallback accepts TRANSFER, GRAPHICS or COMPUTE.")
{
    const std::vector<QueueFamily> silent{{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT, 1u, true}};
    CHECK(FindTransferFamily(silent) == 0u);
    const std::vector<QueueFamily> computeOnly{{0u, VK_QUEUE_SPARSE_BINDING_BIT, 1u, false}, {1u, VK_QUEUE_COMPUTE_BIT, 1u, false}};
    CHECK(FindTransferFamily(computeOnly) == 1u);
    const std::vector<QueueFamily> none{{0u, VK_QUEUE_SPARSE_BINDING_BIT, 1u, false}};
    CHECK_FALSE(FindTransferFamily(none).has_value());
}

FRG_TEST("Graphics and present are one question, not two",
         "Lesson 06 asked one combined question of each family. A family that "
         "draws and another that presents would need two queues and a "
         "hand-over; on a device where one family does both, the mistake of "
         "asking twice never shows.",
         "A family qualifies only if it has GRAPHICS and supportsPresent.")
{
    CHECK(FindGraphicsFamily(Discrete()) == 0u);

    auto noPresent = Discrete();
    noPresent[0].supportsPresent = false;
    CHECK_FALSE(FindGraphicsFamily(noPresent).has_value());

    // A family that presents but cannot draw comes first: present alone does not qualify it.
    const std::vector<QueueFamily> presentFirst{{0u, VK_QUEUE_COMPUTE_BIT, 1u, true},
                                                {1u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
    CHECK_MESSAGE(FindGraphicsFamily(presentFirst) == 1u, "family 0 presents but has no GRAPHICS");
}

FRG_TEST("Ownership transfer is needed only across families, and only when exclusive",
         "Two conditions. An exclusive resource taken by another family "
         "without a transfer has contents that \"are undefined\", in the "
         "specification's words; a concurrent one needs no transfer. Given in "
         "the header: the rule, written out.",
         "Different families AND exclusive sharing.")
{
    CHECK(NeedsOwnershipTransfer(0u, 1u, VK_SHARING_MODE_EXCLUSIVE));
    CHECK_FALSE(NeedsOwnershipTransfer(1u, 1u, VK_SHARING_MODE_EXCLUSIVE));
    CHECK_FALSE(NeedsOwnershipTransfer(0u, 1u, VK_SHARING_MODE_CONCURRENT));
}

FRG_TEST("A compute queue of its own comes from another family, one without graphics first",
         "A device lists each family in one queue create-info at most, and the graphics family's holds the frame's queue: "
         "a second queue is another family's. Of the others, a family without GRAPHICS has queues that are not the "
         "frame's, so its work can run beside the drawing.",
         "Skip graphicsFamily in both scans, whatever its flags. Scan for COMPUTE without GRAPHICS first; only then for "
         "any COMPUTE.")
{
    CHECK(FindSeparateComputeFamily(Discrete(), 0u) == 1u);
    // Family 1 can draw too; family 2 computes alone, and is preferred though it comes later.
    const std::vector<QueueFamily> twoThatDraw{
        {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true},
        {1u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, false},
        {2u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 2u, false}};
    CHECK_MESSAGE(FindSeparateComputeFamily(twoThatDraw, 0u) == 2u, "family 2 has COMPUTE without GRAPHICS: it comes first");
    // The family given is never the answer, whatever its flags: here it is Discrete's family of compute alone.
    CHECK_MESSAGE(FindSeparateComputeFamily(Discrete(), 1u) == 0u, "family 1 was given as the device's own: it cannot be the second");
}

FRG_TEST("Without a family of compute alone, another family with compute will do; with none, there is no second queue",
         "A GPU whose other families all draw can still give compute a queue of its own, in one of them. A GPU with one "
         "family, as the course's, has no other family at all: the device then keeps its one queue, and that is not an "
         "error.",
         "The second scan takes any COMPUTE, and still skips graphicsFamily. When nothing qualifies, std::nullopt.")
{
    const std::vector<QueueFamily> bothDraw{{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true},
                                            {1u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true}};
    CHECK(FindSeparateComputeFamily(bothDraw, 0u) == 1u);
    CHECK(FindSeparateComputeFamily(bothDraw, 1u) == 0u);
    CHECK_FALSE_MESSAGE(FindSeparateComputeFamily(Integrated(), 0u).has_value(), "one family, and it is the graphics one");
    const std::vector<QueueFamily> copiesBeside{{0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT, 1u, true},
                                                {1u, VK_QUEUE_TRANSFER_BIT, 2u, false}};
    CHECK_FALSE_MESSAGE(FindSeparateComputeFamily(copiesBeside, 0u).has_value(), "family 1 only transfers");
    CHECK_FALSE_MESSAGE(FindSeparateComputeFamily({}, 0u).has_value(), "no families at all");
}

FRG_TEST("The queue create-infos ask for one queue of each family, the graphics family's first",
         "Create hands vkCreateDevice one create-info per family it wants a queue of. A family listed twice is a "
         "validation error (VUID-VkDeviceCreateInfo-queueFamilyIndex-02802); a second create-info left out means no "
         "compute queue on a GPU that has a family for it. The course's GPU has one family, so Create never builds two "
         "here: this test builds them from made-up families instead.",
         "Fill one VkDeviceQueueCreateInfo for desc.queueFamilyIndex: sType, a count of 1, the priority's address. "
         "Copy it for the compute family only when there is one and it is another family.")
{
    DeviceDesc desc;
    desc.queueFamilyIndex = 2u;
    desc.queuePriority = 0.5f;
    const std::vector<VkDeviceQueueCreateInfo> two = MakeQueueCreateInfos(desc, 1u);
    REQUIRE_MESSAGE(two.size() == 2u, "a compute family other than the graphics one, and not two create-infos");
    CHECK_MESSAGE(two[0].queueFamilyIndex == 2u, "the first create-info is not the graphics family's");
    CHECK_MESSAGE(two[1].queueFamilyIndex == 1u, "the second create-info is not the compute family's");
    for (const VkDeviceQueueCreateInfo& info : two)
    {
        CHECK(info.sType == VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO);
        CHECK(info.pNext == nullptr);
        CHECK(info.flags == 0u);
        CHECK_MESSAGE(info.queueCount == 1u, "each family gives one queue");
        CHECK_MESSAGE(info.pQueuePriorities == &desc.queuePriority, "the priorities do not point at desc.queuePriority");
    }
    const std::vector<VkDeviceQueueCreateInfo> one = MakeQueueCreateInfos(desc, std::nullopt);
    REQUIRE_MESSAGE(one.size() == 1u, "no compute family, and not one create-info");
    CHECK(one[0].queueFamilyIndex == 2u);
    CHECK(one[0].queueCount == 1u);
    CHECK_MESSAGE(MakeQueueCreateInfos(desc, 2u).size() == 1u,
                  "the compute family given is the graphics family: listing it twice is VUID-VkDeviceCreateInfo-queueFamilyIndex-02802");

    // The five families an AMD Radeon RX 9070 XT reports (driver 25.8.1, Windows 11): what Create meets there.
    const std::vector<QueueFamily> rx9070{
        {0u, VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, true},
        {1u, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 8u, false},
        {2u, VK_QUEUE_TRANSFER_BIT | VK_QUEUE_SPARSE_BINDING_BIT, 2u, false},
        {3u, VK_QUEUE_VIDEO_ENCODE_BIT_KHR, 1u, false},
        {4u, VK_QUEUE_VIDEO_DECODE_BIT_KHR, 1u, false}};
    DeviceDesc amd;
    amd.queueFamilyIndex = 0u;
    const std::vector<VkDeviceQueueCreateInfo> there = MakeQueueCreateInfos(amd, FindSeparateComputeFamily(rx9070, 0u));
    REQUIRE(there.size() == 2u);
    CHECK(there[0].queueFamilyIndex == 0u);
    CHECK_MESSAGE(there[1].queueFamilyIndex == 1u, "family 1 computes without drawing: the compute queue's family there");
}

FRG_TEST("Asking for a compute queue of its own is off until asked, and asks for compute as well",
         "Most apps need one queue. One that asks says so once, in its DeviceFeatureSet; the one queue a GPU without "
         "another compute family gives it is the graphics family's, which must then dispatch, so the same call asks for "
         "compute there too.",
         "Given in the headers: AsyncCompute sets two switches, SetAsyncCompute one field. A failure here means a header "
         "was changed.")
{
    DeviceFeatureSet features;
    CHECK_FALSE(features.WantsAsyncCompute());
    CHECK_FALSE(features.NeedsCompute());
    features.AsyncCompute();
    CHECK(features.WantsAsyncCompute());
    CHECK_MESSAGE(features.NeedsCompute(), "AsyncCompute did not ask for compute on the graphics family");
    CHECK_FALSE(DeviceBuilder().Desc().asyncCompute);
    CHECK(DeviceBuilder().SetAsyncCompute(true).Desc().asyncCompute);
    CHECK_FALSE(DeviceBuilder().SetAsyncCompute(true).SetAsyncCompute(false).Desc().asyncCompute);
}


template <typename T> static T Fake(uintptr_t n) { return reinterpret_cast<T>(n); }

namespace
{
/// What the GPU says of its queue families: the test's own reading, not your code's.
std::vector<VkQueueFamilyProperties> FamiliesOf(VkPhysicalDevice gpu)
{
    uint32_t count = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, families.data());
    return families;
}

/// The family a compute queue of its own should come from, found by the test itself (the rule of
/// FindSeparateComputeFamily, written out again), so that a mistake in your function cannot hide one in Create.
std::optional<uint32_t> ExpectedComputeFamily(VkPhysicalDevice gpu, uint32_t graphicsFamily)
{
    const std::vector<VkQueueFamilyProperties> families = FamiliesOf(gpu);
    for (const bool withoutGraphics : {true, false})
        for (uint32_t i = 0; i < families.size(); ++i)
            if (i != graphicsFamily && (families[i].queueFlags & VK_QUEUE_COMPUTE_BIT) &&
                !(withoutGraphics && (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)))
                return i;
    return std::nullopt;
}
} // namespace

FRG_TEST("A command pool's switches become its flags",
         "Resettable by default — each buffer reset on its own; transient when buffers live briefly; protected. "
         "Each switch sets or clears one bit and leaves the others.",
         "SetResettable, SetTransient and SetProtected each set or clear their bit.")
{
    VkBaseOutStructure extra{};   // a structure of yours, chained in pNext
    const auto b = CommandPoolBuilder().SetQueueFamily(3u).SetTransient(true).SetResettable(false).SetDebugName("uploads")
                       .AddExtensionStruct(&extra);
    const auto i = MakeCommandPoolCreateInfo(b.Desc());
    CHECK(i.sType == VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
    CHECK_MESSAGE(i.pNext == &extra, "the pool's create-info does not carry the structure added to it");
    CHECK(i.queueFamilyIndex == 3u);
    CHECK(i.flags == VK_COMMAND_POOL_CREATE_TRANSIENT_BIT);
    CHECK(MakeCommandPoolCreateInfo(CommandPoolDesc{}).flags == VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
    CHECK(MakeCommandPoolCreateInfo(CommandPoolBuilder().SetProtected(true).Desc()).flags ==
          (VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT | VK_COMMAND_POOL_CREATE_PROTECTED_BIT));
}

FRG_TEST("Buffers are allocated primary or secondary, and begun with their usage",
         "A secondary buffer is recorded elsewhere and executed from a primary one; its begin-info carries what it "
         "inherits. One-time submission is the default — Begin(true) means exactly that.",
         "Fill the allocate-info and begin-info; ONE_TIME_SUBMIT is 1, so the old Begin(true) keeps its meaning.")
{
    const auto a = MakeCommandBufferAllocateInfo(Fake<VkCommandPool>(0x70), VK_COMMAND_BUFFER_LEVEL_SECONDARY, 4u);
    CHECK(a.commandPool == Fake<VkCommandPool>(0x70));
    CHECK(a.level == VK_COMMAND_BUFFER_LEVEL_SECONDARY);
    CHECK(a.commandBufferCount == 4u);
    VkCommandBufferInheritanceInfo inherit{};  inherit.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
    const auto b = MakeCommandBufferBeginInfo(VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT, &inherit);
    CHECK(b.flags == (VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT));
    CHECK(b.pInheritanceInfo == &inherit);
    CHECK(VkCommandBufferUsageFlags(true) == VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
}

FRG_TEST("A fence can start signalled, and carry structures of yours",
         "Signalled, so the first frame's wait returns at once; an export structure to share it with another API.",
         "The SIGNALED flag exactly when asked; your structures in pNext.")
{
    VkExportFenceCreateInfo exportInfo{};  exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_FENCE_CREATE_INFO;
    const auto i = MakeFenceCreateInfo(FenceBuilder().SetSignalled(true).AddExtensionStruct(&exportInfo).Desc());
    CHECK(i.flags == VK_FENCE_CREATE_SIGNALED_BIT);
    CHECK(i.pNext == &exportInfo);
    CHECK(MakeFenceCreateInfo(FenceDesc{}).flags == 0u);
}

FRG_TEST("A timeline semaphore chains its type first; a binary one does not",
         "The timeline's type and starting value go in a structure you own, chained before your own structures.",
         "Fill the storage only for a timeline.")
{
    VkExportSemaphoreCreateInfo exportInfo{};  exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO;
    VkSemaphoreTypeCreateInfo type{};
    const auto t = MakeSemaphoreCreateInfo(SemaphoreBuilder().SetTimeline(40u).AddExtensionStruct(&exportInfo).Desc(), type);
    REQUIRE(t.pNext == &type);
    CHECK(type.semaphoreType == VK_SEMAPHORE_TYPE_TIMELINE);
    CHECK(type.initialValue == 40u);
    CHECK(type.pNext == &exportInfo);
    VkSemaphoreTypeCreateInfo unused{};
    SemaphoreDesc binary; binary.extensionStructs = {&exportInfo};
    CHECK(MakeSemaphoreCreateInfo(binary, unused).pNext == &exportInfo);
}

FRG_TEST("A submission lists its waits, command buffers and signals, in order",
         "Each wait with the stages it blocks, each signal with the stages it follows, values for timelines — as "
         "VkSubmitInfo2 reads them.",
         "Three lists in the description; the submit-info points at them, and carries the flags and your structures.")
{
    // An AddWait that asserted for two different semaphores counts here, and fails the test, instead of ending the run.
    FRG::Test::ExpectAssertions expect;
    const auto imageAvailable = Fake<VkSemaphore>(1), timeline = Fake<VkSemaphore>(2), renderFinished = Fake<VkSemaphore>(3);
    VkBaseOutStructure extra{};   // a structure of yours, chained in pNext
    const auto b = SubmitBuilder()
        .AddWait(imageAvailable, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT)
        .AddWait(timeline, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, 17u)
        .AddCommandBuffer(Fake<VkCommandBuffer>(0x10)).AddCommandBuffer(Fake<VkCommandBuffer>(0x11))
        .AddSignal(renderFinished, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT)
        .AddFlags(VK_SUBMIT_PROTECTED_BIT).AddExtensionStruct(&extra);
    CHECK_MESSAGE(expect.Count() == 0u, "AddWait asserted for two different semaphores");
    const auto i = MakeSubmitInfo(b.Desc());
    CHECK(i.sType == VK_STRUCTURE_TYPE_SUBMIT_INFO_2);
    CHECK_MESSAGE(i.pNext == &extra, "the submit-info does not carry the structure added to it");
    CHECK_MESSAGE(i.flags == VK_SUBMIT_PROTECTED_BIT, "the submit-info does not carry the flags added to it");
    REQUIRE(i.waitSemaphoreInfoCount == 2u);
    CHECK(i.pWaitSemaphoreInfos[0].semaphore == imageAvailable);
    CHECK(i.pWaitSemaphoreInfos[0].stageMask == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
    CHECK(i.pWaitSemaphoreInfos[1].value == 17u);
    REQUIRE(i.commandBufferInfoCount == 2u);
    CHECK(i.pCommandBufferInfos[1].commandBuffer == Fake<VkCommandBuffer>(0x11));
    CHECK(i.pCommandBufferInfos[0].sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO);
    REQUIRE(i.signalSemaphoreInfoCount == 1u);
    CHECK(i.pSignalSemaphoreInfos[0].semaphore == renderFinished);
    CHECK_MESSAGE(i.pSignalSemaphoreInfos[0].stageMask == VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, "the signal lost its stages");
    const auto twice = SubmitBuilder().AddWait(imageAvailable, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT).AddWait(imageAvailable, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT);
    CHECK(expect.Count() == 1u);
    CHECK(twice.Desc().waits.size() == 1u);
}

// ------------------------------------------------------------------ timelines, submission and command buffers on the GPU

namespace {
std::unique_ptr<FRG::Test::Kit> TimelineKit() { return FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetTimelineSemaphores(true); }); }
// A command buffer that fills `b` with `value`, recorded and ended, ready to submit.
VkCommandBuffer FillCommands(FRG::Test::Kit& kit, const Buffer& b, uint32_t value)
{
    auto cb = kit.pool->AllocatePrimary();
    REQUIRE(cb);
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    REQUIRE(vkBeginCommandBuffer(*cb, &begin) == VK_SUCCESS);
    vkCmdFillBuffer(*cb, b.Handle(), 0u, VK_WHOLE_SIZE, value);
    REQUIRE(vkEndCommandBuffer(*cb) == VK_SUCCESS);
    return *cb;
}
} // namespace

FRG_TEST("A timeline counts, is raised from the host, and a wait that runs out is not an error",
         "A timeline semaphore is a counter the CPU and GPU can both raise and wait on - one object instead of a fence and a "
         "semaphore per frame. \"Not there yet\" is its normal answer to a short wait.",
         "A wrong starting value means initialValue never reached VkSemaphoreTypeCreateInfo. A Signal that does not show in "
         "Value means vkSignalSemaphore was not called. An Error-level log line for a short wait means VK_TIMEOUT was treated "
         "as a failure: it is ErrorCode::Timeout, logged by no one.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = TimelineKit();
        auto timeline = TimelineSemaphore::Create(kit->gpu.device, 5u);
        REQUIRE_MESSAGE(timeline, "no timeline: " << (timeline ? "" : timeline.GetError().Detail()));
        auto v = timeline->Value();
        REQUIRE(v);
        CHECK_MESSAGE(*v == 5u, "created at 5, reads " << *v);
        REQUIRE(timeline->Signal(7u));
        CHECK(*timeline->Value() == 7u);
        CHECK(timeline->WaitFor(7u, 0u));
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        const auto early = timeline->WaitFor(8u, 1'000'000u);
        Log::ClearSinks();
        REQUIRE_FALSE_MESSAGE(early, "waiting for 8 on a timeline at 7 succeeded");
        CHECK(early.GetError().Code() == ErrorCode::Timeout);
        const auto records = sink->Records();
        CHECK_MESSAGE(std::none_of(records.begin(), records.end(), [](const LogRecord& r) { return r.level >= LogLevel::Error; }), "a timeout was logged as an error");
        auto semaphore = Semaphore::CreateTimeline(kit->gpu.device, 3u);
        REQUIRE(semaphore);
        CHECK(semaphore->IsTimeline());
        CHECK(semaphore->WaitValue(3u, 0u));
        CHECK_MESSAGE(!semaphore->WaitValue(4u, 1'000'000u), "Semaphore::WaitValue for 4 on a timeline at 3 succeeded");
        auto binary = Semaphore::Create(kit->gpu.device);
        REQUIRE(binary);
        const auto onBinary = binary->WaitValue(1u, 0u);
        REQUIRE_FALSE_MESSAGE(onBinary, "WaitValue on a binary semaphore succeeded");
        CHECK(onBinary.GetError().Code() == ErrorCode::InvalidArgument);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A host signal that does not raise the timeline is refused before Vulkan sees it",
         "Vulkan requires a host signal to be greater than the timeline's value. The course's driver, given 5 or 7 for a "
         "timeline at 7, lost the device, and the next call on that device, a read of its value, failed too (Lesson 59 "
         "measured it with a messenger that lets the call through; the tests' messenger stops it).",
         "Signal reads Value first and refuses a value not above it with ErrorCode::InvalidArgument, without calling "
         "vkSignalSemaphore. A VulkanCallFailed here, with the layer's report of VUID-VkSemaphoreSignalInfo-value-03258, "
         "means the call was made.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = TimelineKit();
        auto timeline = TimelineSemaphore::Create(kit->gpu.device, 7u);
        REQUIRE(timeline);
        for (const uint64_t v : {5u, 7u})
        {
            const auto refused = timeline->Signal(v);
            REQUIRE_FALSE_MESSAGE(refused, "Signal(" << v << ") on a timeline at 7 succeeded");
            CHECK_MESSAGE(refused.GetError().Code() == ErrorCode::InvalidArgument, "Signal(" << v << "): " << refused.GetError().Detail());
        }
        auto still = timeline->Value();
        REQUIRE_MESSAGE(still, "the timeline cannot be read after the refused signals: " << (still ? "" : still.GetError().Detail()));
        CHECK(*still == 7u);
        REQUIRE(timeline->Signal(8u));
        CHECK(*timeline->Value() == 8u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The GPU raises a timeline through SubmitBuilder, and the CPU waits for exactly that value",
         "Frame pacing with timelines: submit, have the GPU raise the counter to the frame's number, and wait for that "
         "number before reusing the frame's resources.",
         "A wait that times out means the signal never reached vkQueueSubmit2: AddSignal's semaphore, stage and value go "
         "into a VkSemaphoreSubmitInfo in pSignalSemaphoreInfos. Stale data after the wait means the value signalled was "
         "not the one waited for.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = TimelineKit();
        auto timeline = TimelineSemaphore::Create(kit->gpu.device, 0u);
        REQUIRE(timeline);
        Buffer b = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        const VkCommandBuffer cb = FillCommands(*kit, b, 0xAB1Eu);
        const auto sent = SubmitBuilder().AddCommandBuffer(cb).AddSignal(timeline->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 1u)
                              .Submit(kit->gpu.device.GraphicsQueue());
        REQUIRE_MESSAGE(sent, "Submit failed: " << (sent ? "" : sent.GetError().Detail()));
        REQUIRE_MESSAGE(timeline->WaitFor(1u, 5'000'000'000ull), "the timeline did not reach 1 within 5 seconds");
        CHECK(FRG::Test::Words(b, 1u)[0] == 0xAB1Eu);
        REQUIRE(kit->gpu.device.WaitIdle());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A GPU wait holds work back until the host raises the timeline",
         "Waits are how one queue's work waits for another's - or for the CPU. Work that runs before its wait is "
         "satisfied reads data that is not there yet.",
         "Work that ran before the host signalled means AddWait never reached pWaitSemaphoreInfos, or with the wrong value. "
         "Work that never runs means the wait's value is higher than any signal.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    FRG::Test::ExpectAssertions expect;   // an assert of yours fails this test instead of ending the run
    {
        auto kit = TimelineKit();
        auto timeline = TimelineSemaphore::Create(kit->gpu.device, 0u);
        REQUIRE(timeline);
        Buffer b = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        std::memset(b.MappedData(), 0, 64u);
        const VkCommandBuffer cb = FillCommands(*kit, b, 0x60u);
        // Whatever fails below, the GPU work must not be left waiting forever: destroying the device waits for it, and the
        // test would hang instead of failing. Released with plain Vulkan, so a broken Signal of yours cannot stop it.
        struct Release final {
            VkDevice d; VkSemaphore s;
            ~Release() { uint64_t v = 0; vkGetSemaphoreCounterValue(d, s, &v);
                         if (v < 10u) { VkSemaphoreSignalInfo si{}; si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO; si.semaphore = s; si.value = 10u;
                                        vkSignalSemaphore(d, &si); }
                         vkDeviceWaitIdle(d); }
        } release{kit->gpu.device.Handle(), timeline->Handle()};
        REQUIRE(SubmitBuilder().AddWait(timeline->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 10u).AddCommandBuffer(cb)
                    .AddSignal(timeline->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 11u).Submit(kit->gpu.device.GraphicsQueue()));
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK_MESSAGE(FRG::Test::Words(b, 1u)[0] == 0u, "the work ran before the value it waits for was signalled");
        CHECK(*timeline->Value() < 11u);
        REQUIRE(timeline->Signal(10u));
        REQUIRE_MESSAGE(timeline->WaitFor(11u, 5'000'000'000ull), "after the host signalled 10, the work did not signal 11 within 5 seconds");
        CHECK(FRG::Test::Words(b, 1u)[0] == 0x60u);
        REQUIRE(kit->gpu.device.WaitIdle());
    }
    CHECK_MESSAGE(expect.Count() == 0u, "an engine assert fired: " << (expect.fired.empty() ? std::string() : expect.fired.front().message));
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

namespace {
// Submits cb so that it stays pending until Release(): its submission waits for value 1 of a timeline nobody else raises.
struct HeldPending final
{
    FRG::Test::Kit& kit;
    std::optional<TimelineSemaphore> gate;
    explicit HeldPending(FRG::Test::Kit& k, VkCommandBuffer cb, VkFence fence) : kit(k)
    {
        auto g = TimelineSemaphore::Create(kit.gpu.device, 0u);
        REQUIRE(g);
        gate.emplace(std::move(g).Value());
        REQUIRE(SubmitBuilder().AddWait(gate->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 1u).AddCommandBuffer(cb)
                    .Submit(kit.gpu.device.GraphicsQueue(), fence));
    }
    // With plain Vulkan, so a broken Signal of yours cannot leave the work waiting, and the device's destruction hanging.
    void Release()
    {
        if (!gate) return;
        VkSemaphoreSignalInfo si{}; si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO; si.semaphore = gate->Handle(); si.value = 1u;
        vkSignalSemaphore(kit.gpu.device.Handle(), &si);
        vkDeviceWaitIdle(kit.gpu.device.Handle());
        gate.reset();
    }
    ~HeldPending() { Release(); }
};
} // namespace

FRG_TEST("A command buffer's state follows its life, and a step it does not have is refused",
         "Vulkan never says what state a buffer is in, and the course's driver accepted each forbidden step Lesson 59 "
         "measured, when the layer let the call through. The engine keeps the state, so it can refuse Begin and Reset "
         "while the GPU may be reading the buffer, and a Begin of a one-time buffer that has run.",
         "A state that does not move means Begin, End, Reset, MarkSubmitted or MarkComplete did not set it. A Begin or "
         "Reset accepted while pending means the lifecycle was not asked first. Executable, not Invalid, after a one-time "
         "buffer completed means MarkComplete ignored the usage Begin was given.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    // A Mark call out of turn asserts. Held here, the assert fails this test instead of ending the whole run; and each
    // Mark call below is made only from the state it expects, so a wrong state stops the test first, with its name.
    FRG::Test::ExpectAssertions expect;
    {
        auto kit = TimelineKit();
        auto handle = kit->pool->AllocatePrimary();
        REQUIRE(handle);
        CommandBuffer cb(*handle);
        CHECK(cb.Handle() == *handle);
        CHECK(cb.State() == RecordingState::Initial);
        CHECK_MESSAGE(!cb.End(), "End was accepted on a buffer that was never begun");
        REQUIRE(cb.Begin());
        CHECK(cb.State() == RecordingState::Recording);
        CHECK_MESSAGE(!cb.Begin(), "Begin was accepted on a buffer that is recording");
        Buffer b = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        vkCmdFillBuffer(cb.Handle(), b.Handle(), 0u, VK_WHOLE_SIZE, 0x5747u);
        REQUIRE(cb.End());
        REQUIRE(cb.State() == RecordingState::Executable);
        auto fence = Fence::Create(kit->gpu.device);
        REQUIRE(fence);
        {
            HeldPending held(*kit, cb.Handle(), fence->Handle());
            cb.MarkSubmitted();
            CHECK(cb.State() == RecordingState::Pending);
            CHECK_MESSAGE(!cb.Begin(), "Begin was accepted on a buffer the GPU has not finished with");
            CHECK_MESSAGE(!cb.Reset(), "Reset was accepted on a buffer the GPU has not finished with");
            CHECK(cb.State() == RecordingState::Pending);
            held.Release();
        }
        REQUIRE(fence->Wait(5'000'000'000ull));
        REQUIRE(cb.State() == RecordingState::Pending);
        cb.MarkComplete();
        CHECK_MESSAGE(cb.State() == RecordingState::Invalid, "begun with ONE_TIME_SUBMIT (Begin's default) and completed, it is invalid");
        CHECK(FRG::Test::Words(b, 1u)[0] == 0x5747u);
        const auto again = cb.Begin();
        REQUIRE_FALSE_MESSAGE(again, "Begin was accepted on an invalid buffer, which must be reset first");
        CHECK(again.GetError().Code() == ErrorCode::InvalidArgument);
        REQUIRE(cb.Reset());
        CHECK(cb.State() == RecordingState::Initial);
        REQUIRE(cb.Begin());
        REQUIRE(cb.End());
    }
    CHECK_MESSAGE(expect.Count() == 0u, "an engine assert fired: " << (expect.fired.empty() ? std::string() : expect.fired.front().message));
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A buffer begun without ONE_TIME_SUBMIT is executable again when it completes, and runs again",
         "Recorded once, submitted every frame: a buffer begun without ONE_TIME_SUBMIT returns to executable when its "
         "execution completes, and can be submitted again as it is.",
         "Invalid here means MarkComplete made every buffer invalid: only ONE_TIME_SUBMIT does that. The word not filled "
         "again means the second submission did not run.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    FRG::Test::ExpectAssertions expect;   // as in the test before: an assert fails this test instead of ending the run
    {
        auto kit = TimelineKit();
        auto handle = kit->pool->AllocatePrimary();
        REQUIRE(handle);
        CommandBuffer cb(*handle);
        Buffer b = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        REQUIRE(cb.Begin(0u));
        vkCmdFillBuffer(cb.Handle(), b.Handle(), 0u, VK_WHOLE_SIZE, 0x4E57u);
        REQUIRE(cb.End());
        auto fence = Fence::Create(kit->gpu.device);
        REQUIRE(fence);
        for (int run = 0; run < 2; ++run)
        {
            REQUIRE_MESSAGE(cb.State() == RecordingState::Executable, "run " << run + 1 << ": not executable before it is submitted");
            std::memset(b.MappedData(), 0, 64u);
            REQUIRE(fence->Reset());
            REQUIRE(SubmitBuilder().AddCommandBuffer(cb.Handle()).Submit(kit->gpu.device.GraphicsQueue(), fence->Handle()));
            cb.MarkSubmitted();
            REQUIRE(fence->Wait(5'000'000'000ull));
            REQUIRE_MESSAGE(cb.State() == RecordingState::Pending, "run " << run + 1 << ": not pending after MarkSubmitted");
            cb.MarkComplete();
            CHECK_MESSAGE(cb.State() == RecordingState::Executable, "run " << run + 1 << ": not executable after it completed");
            CHECK_MESSAGE(FRG::Test::Words(b, 1u)[0] == 0x4E57u, "run " << run + 1 << " did not fill the buffer");
        }
    }
    CHECK_MESSAGE(expect.Count() == 0u, "an engine assert fired: " << (expect.fired.empty() ? std::string() : expect.fired.front().message));
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Marking a step a buffer did not take is a bug, and changes nothing",
         "MarkSubmitted and MarkComplete record what happened outside the wrapper: a submission, a completion. Called "
         "out of turn, they would make the state say something false, and every later check would rest on it.",
         "Each asserts its starting state (Executable, Pending) with FRG_ASSERT, and leaves the state as it was when "
         "that is wrong. Nothing here calls Vulkan: the handle is a made-up one.")
{
    FRG::Test::ExpectAssertions expect;
    CommandBuffer cb(Fake<VkCommandBuffer>(0x59));
    cb.MarkSubmitted();
    CHECK(expect.Count() == 1u);
    CHECK(cb.State() == RecordingState::Initial);
    cb.MarkComplete();
    CHECK(expect.Count() == 2u);
    CHECK(cb.State() == RecordingState::Initial);
}

FRG_TEST("A submission that fails says so once, at Error",
         "A submission is where a lost device shows first, and where the validation layer's errors about a submission "
         "arrive. A failure nobody logs is found later, somewhere else.",
         "Submit logs the error Queue::Submit returned, once, at Error, and returns it. Here the fence is already "
         "signalled, which the layer reports (VUID-vkQueueSubmit2-fence-04894).")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing reports the mistake");
    auto kit = TimelineKit();
    auto fence = FenceBuilder().SetSignalled(true).Build(kit->gpu.device);
    REQUIRE(fence);
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    const auto sent = SubmitBuilder().Submit(kit->gpu.device.GraphicsQueue(), fence->Handle());
    Log::ClearSinks();
    REQUIRE_FALSE_MESSAGE(sent, "a submission with a signalled fence succeeded");
    // The layer's own report arrives as an Error line too, in the Validation category: Submit's is the one in Sync.
    const auto records = sink->Records();
    const auto mine = std::count_if(records.begin(), records.end(),
                                    [](const LogRecord& r) { return r.level >= LogLevel::Error && r.category == "Sync"; });
    CHECK_MESSAGE(mine == 1, mine << " Error lines in the Sync category; once is what Submit owes");
    for (const auto& r : records)
        if (r.level >= LogLevel::Error && r.category == "Sync")
            CHECK_MESSAGE(r.message.find("vkQueueSubmit2") != std::string::npos, "Submit's line does not name the call: " << r.message);
    REQUIRE(kit->gpu.device.WaitIdle());
}

// ------------------------------------------------------------------ found by the object-layer guard: every public function tested

FRG_TEST("The remaining submit and command pool setters land in the description",
         "Protected submissions, transient pools, and extension structures for both - each one setter.",
         "A default where the value was set means the setter did not store it; the command pool's flags add to its default, "
         "RESET_COMMAND_BUFFER.")
{
    int extra = 0;
    SubmitBuilder s;
    s.AddFlags(VK_SUBMIT_PROTECTED_BIT).AddExtensionStruct(&extra);
    CHECK(s.Desc().flags == VK_SUBMIT_PROTECTED_BIT);
    CHECK(s.Desc().extensionStructs == std::vector<void*>{&extra});
    CommandPoolBuilder p;
    p.AddFlags(VK_COMMAND_POOL_CREATE_TRANSIENT_BIT).AddExtensionStruct(&extra);
    CHECK((p.Desc().flags & VK_COMMAND_POOL_CREATE_TRANSIENT_BIT) != 0u);
    CHECK((p.Desc().flags & VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT) != 0u);
    CHECK(p.Desc().extensionStructs == std::vector<void*>{&extra});
}

FRG_TEST("CommandPoolBuilder builds a pool that hands out command buffers",
         "Per-thread and per-frame pools are made this way.",
         "A failure means Build did not pass its description to CommandPool::Create.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto pool = CommandPoolBuilder().SetQueueFamily(gpu.device.GraphicsQueue().FamilyIndex()).AddFlags(VK_COMMAND_POOL_CREATE_TRANSIENT_BIT).Build(gpu.device);
        REQUIRE_MESSAGE(pool, "Build failed: " << (pool ? "" : pool.GetError().Detail()));
        CHECK(pool->AllocatePrimary());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ApplyTo passes the wish for a compute queue of its own to the builder",
         "An app says what it needs once, in its DeviceFeatureSet, and App::CreateDevice makes the device from it through "
         "ApplyTo. A wish ApplyTo drops never reaches Device::Create: the app then runs on one queue on every GPU, and "
         "nothing says so.",
         "Once the GPU is known to have everything required, give the builder WantsAsyncCompute() with SetAsyncCompute, "
         "beside SetComputeRequired.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    DeviceFeatureSet asked;
    asked.AsyncCompute();
    DeviceBuilder withWish;
    REQUIRE(asked.ApplyTo(withWish, gpu.device.PhysicalHandle()));
    CHECK_MESSAGE(withWish.Desc().asyncCompute, "AsyncCompute was asked for, and the builder's description does not ask for it");
    CHECK(withWish.Requirements().needsCompute);
    DeviceFeatureSet plain;
    DeviceBuilder without;
    REQUIRE(plain.ApplyTo(without, gpu.device.PhysicalHandle()));
    CHECK_FALSE_MESSAGE(without.Desc().asyncCompute, "nothing asked for a compute queue of its own, and the description does");
}

FRG_TEST("Asked for, the device has a compute queue of another family where the GPU has one, and the graphics queue where not",
         "An app gives its compute work to ComputeQueue() and runs on every GPU: where a family beside the graphics one "
         "has compute (most discrete GPUs), on a queue of its own that can work beside the frame; on a GPU with one "
         "family (the course's), on the graphics queue. HasAsyncComputeQueue says which, so the app knows whether a "
         "resource moving between the two queues needs an ownership transfer.",
         "In Create, only with desc.asyncCompute: FindSeparateComputeFamily of the GPU's families and "
         "desc.queueFamilyIndex; if it finds one, a second VkDeviceQueueCreateInfo for it, and its queue 0 after "
         "vkCreateDevice. Two create-infos of one family are a validation error (VUID-VkDeviceCreateInfo-queueFamilyIndex-"
         "02802). ComputeQueue: that queue when it exists, the graphics queue otherwise. A log line naming a compute queue "
         "family when there is none: its ending is not conditional.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        // Not asked for: one queue, on every GPU.
        auto plain = FRG::Test::MakeGpu();
        CHECK_FALSE_MESSAGE(plain.device.HasAsyncComputeQueue(), "a compute queue of its own, made without asyncCompute");
        CHECK_MESSAGE(plain.device.ComputeQueue().Handle() == plain.device.GraphicsQueue().Handle(),
                      "without asyncCompute, ComputeQueue is not the graphics queue");
        CHECK(plain.device.ComputeQueue().FamilyIndex() == plain.device.GraphicsQueue().FamilyIndex());

        // Asked for: queue 0 of another family where there is one, the graphics queue where there is not.
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        auto gpu = FRG::Test::MakeGpu([](DeviceBuilder& b) { b.SetAsyncCompute(true); });
        Log::ClearSinks();
        const Device& device = gpu.device;
        const Queue& graphics = device.GraphicsQueue();
        const Queue& compute = device.ComputeQueue();
        REQUIRE_MESSAGE(compute.Handle() != VK_NULL_HANDLE, "ComputeQueue has a null handle: with no queue of its own, it gives the graphics queue");
        const auto records = sink->Records();
        const auto said = std::find_if(records.begin(), records.end(), [](const LogRecord& r) {
            return r.level == LogLevel::Info && r.message.rfind("Device created: ", 0) == 0; });
        REQUIRE_MESSAGE(said != records.end(), "no Info line beginning \"Device created: \"");
        const std::optional<uint32_t> expected = ExpectedComputeFamily(device.PhysicalHandle(), graphics.FamilyIndex());
        if (expected)
        {
            REQUIRE_MESSAGE(device.HasAsyncComputeQueue(), "this GPU has family " << *expected << " for compute beside family "
                            << graphics.FamilyIndex() << ", and the device made no queue of it");
            CHECK(compute.FamilyIndex() == *expected);
            if (compute.FamilyIndex() == *expected)
            {
                VkQueue direct = VK_NULL_HANDLE;
                vkGetDeviceQueue(device.Handle(), *expected, 0u, &direct);
                CHECK_MESSAGE(compute.Handle() == direct, "ComputeQueue is not queue 0 of family " << *expected);
            }
            CHECK(NeedsOwnershipTransfer(graphics.FamilyIndex(), compute.FamilyIndex(), VK_SHARING_MODE_EXCLUSIVE));
            const std::string ending = ", compute queue family " + std::to_string(*expected);
            CHECK_MESSAGE(said->message.ends_with(ending), "the line does not end \"" << ending << "\": " << said->message);
        }
        else
        {
            CHECK_FALSE_MESSAGE(device.HasAsyncComputeQueue(), "no family beside " << graphics.FamilyIndex()
                                << " has compute, yet HasAsyncComputeQueue says there is a queue of its own");
            CHECK_MESSAGE(compute.Handle() == graphics.Handle(), "with no queue of its own, ComputeQueue is not the graphics queue");
            CHECK(compute.FamilyIndex() == graphics.FamilyIndex());
            CHECK_MESSAGE(said->message.find("compute queue") == std::string::npos,
                          "the device has one queue, and the line names a compute queue: " << said->message);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
