/**
 * @file    Test108Diagnostics.cpp
 * @brief   Lesson 108. Names that the layer's messages show, a queue's labels kept balanced, the device lost recognised,
 *          and a device fault read as lines a person can follow.
 */
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <Debug/Diagnostics.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>

#include <array>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Debug;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

TEST_SUITE("L108")
{

namespace
{
bool Says(const std::vector<std::string>& lines, const char* text)
{
    for (const std::string& l : lines)
        if (l.find(text) != std::string::npos) return true;
    return false;
}

// What the layer's last error said of labels: the framework's own messages carry only the text, so a messenger of the
// test's own reads the report's label fields.
struct Heard
{
    int                      errors{0};
    std::vector<std::string> commandBufferLabels;   // as the layer lists them
    std::vector<std::string> queueLabels;
    std::vector<std::string> objectNames;           // the names of the report's objects, "" for one without
    std::array<float, 4>     frameColour{};         // the colour of the command buffer label "frame"
};

VKAPI_ATTR VkBool32 VKAPI_CALL Listen(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                      const VkDebugUtilsMessengerCallbackDataEXT* d, void* user)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    Heard& h = *static_cast<Heard*>(user);
    ++h.errors;
    h.commandBufferLabels.clear();
    h.queueLabels.clear();
    h.objectNames.clear();
    for (uint32_t i = 0; i < d->objectCount; ++i) h.objectNames.emplace_back(d->pObjects[i].pObjectName ? d->pObjects[i].pObjectName : "");
    for (uint32_t i = 0; i < d->cmdBufLabelCount; ++i)
    {
        h.commandBufferLabels.emplace_back(d->pCmdBufLabels[i].pLabelName ? d->pCmdBufLabels[i].pLabelName : "");
        if (h.commandBufferLabels.back() == "frame") std::memcpy(h.frameColour.data(), d->pCmdBufLabels[i].color, sizeof(float) * 4u);
    }
    for (uint32_t i = 0; i < d->queueLabelCount; ++i)
        h.queueLabels.emplace_back(d->pQueueLabels[i].pLabelName ? d->pQueueLabels[i].pLabelName : "");
    // The calls these tests report are mistakes on purpose, and a driver given one may do anything: AMD's crashed the
    // whole test run at the dispatch with no pipeline (9 November, RX 9070 XT). VK_TRUE makes the validation layer
    // stop the call there, so it never reaches the driver: a recorded command is left out, a submit returns
    // VK_ERROR_VALIDATION_FAILED_EXT (Lesson 108, cases 11 and 12). This messenger lives only inside these tests.
    return VK_TRUE;
}

// A messenger of the test's own, with Listen, for as long as it lives.
class Listening
{
public:
    Listening(VkInstance instance, Heard& heard) : instance_{instance}
    {
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = Listen;
        mi.pUserData = &heard;
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        destroy_ = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (create && destroy_ && create(instance, &mi, nullptr, &messenger_) != VK_SUCCESS) messenger_ = VK_NULL_HANDLE;
    }
    ~Listening() { if (messenger_ != VK_NULL_HANDLE) destroy_(instance_, messenger_, nullptr); }
    Listening(const Listening&) = delete;
    Listening& operator=(const Listening&) = delete;
    [[nodiscard]] bool Ok() const noexcept { return messenger_ != VK_NULL_HANDLE; }

private:
    VkInstance                         instance_{VK_NULL_HANDLE};
    PFN_vkDestroyDebugUtilsMessengerEXT destroy_{nullptr};
    VkDebugUtilsMessengerEXT           messenger_{VK_NULL_HANDLE};
};

bool Has(const std::vector<std::string>& names, const char* name)
{
    for (const std::string& n : names)
        if (n == name) return true;
    return false;
}

VkDeviceFaultAddressInfoEXT Address(VkDeviceFaultAddressTypeEXT type, VkDeviceAddress reported, VkDeviceSize precision)
{
    VkDeviceFaultAddressInfoEXT a{};
    a.addressType = type;
    a.reportedAddress = reported;
    a.addressPrecision = precision;
    return a;
}
} // namespace

FRG_TEST("A name given to a buffer is in the layer's report about it",
         "Lesson 108 measured the same mistake reported with the buffer as a bare handle, then, once named "
         "\"particles\", with that name among the report's objects: the one change that turns a handle into a place in "
         "the code.",
         "Load from the instance; Name with VK_OBJECT_TYPE_BUFFER and the handle as 64 bits.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing would report the mistake");
    auto kit = FRG::Test::MakeKit();
    Result<DebugUtils> utils = DebugUtils::Load(kit->gpu.instance.Handle());
    REQUIRE_MESSAGE(utils, (utils ? "" : utils.GetError().Detail()));
    Buffer buffer = FRG::Test::MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
    const FRG::Test::ValidationWatch naming;   // the name itself must be given right: its type, not VK_OBJECT_TYPE_UNKNOWN
    CHECK(utils->Name(kit->gpu.device.Handle(), VK_OBJECT_TYPE_BUFFER, uint64_t(buffer.Handle()), "lesson 108 particles") == VK_SUCCESS);
    CHECK_MESSAGE(naming.New() == 0u, "naming the buffer was itself reported: " << LastValidationErrorOnThisThread());
    const VkDevice d = kit->gpu.device.Handle();
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = kit->pool->Handle();
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    REQUIRE(vkAllocateCommandBuffers(d, &ai, &cmd) == VK_SUCCESS);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    REQUIRE(vkBeginCommandBuffer(cmd, &bi) == VK_SUCCESS);
    Heard heard;
    {
        const Listening listening(kit->gpu.instance.Handle(), heard);   // stops the fill in the layer: no driver sees it
        REQUIRE(listening.Ok());
        utils->Begin(cmd, "upload");
        vkCmdFillBuffer(cmd, buffer.Handle(), 2u, 16u, 0u);   // offset 2: VUID-vkCmdFillBuffer-dstOffset-00025, on purpose
        utils->End(cmd);
    }
    REQUIRE(vkEndCommandBuffer(cmd) == VK_SUCCESS);       // recorded only: never submitted
    vkFreeCommandBuffers(d, kit->pool->Handle(), 1u, &cmd);
    REQUIRE_MESSAGE(heard.errors >= 1, "the layer did not report the fill at offset 2 at all");
    // The name is read from the report's objects, where every report lists them; its text does not name it in layer
    // 1.4.357 (Lesson 108, Step 2), so the text is not checked.
    CHECK_MESSAGE(Has(heard.objectNames, "lesson 108 particles"), "the report's objects were not named: " << LastValidationErrorOnThisThread());
}

FRG_TEST("DebugUtils loads only from an instance made with VK_EXT_debug_utils",
         "Lesson 108 measured vkGetInstanceProcAddr giving none of the six commands on an instance made without the "
         "extension, with the layer and without it: Load must say so then, not hand back null pointers to call.",
         "The six commands from vkGetInstanceProcAddr; any of them null: FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    auto plain = InstanceBuilder().SetApplicationName("frg GPU test, no validation").SetValidation(false).Build();
    REQUIRE_MESSAGE(plain, "an instance without validation could not be made: " << (plain ? "" : plain.GetError().Detail()));
    REQUIRE_FALSE(plain->HasExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME));
    const Result<DebugUtils> utils = DebugUtils::Load(plain->Handle());
    REQUIRE_FALSE(utils);
    CHECK(utils.GetError().Code() == ErrorCode::FeatureUnsupported);
}

FRG_TEST("A command buffer's labels and the queue's are in the layer's reports about them",
         "Lesson 108 measured the layer listing a command buffer's labels, the colour and the point label too, in a "
         "report whose objects include that command buffer, and the queue's label in a report about the queue, gone "
         "once ended.",
         "Begin with the colour copied in; Insert; BeginQueue and EndQueue, each through the command Load found.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing would report the mistakes");
    auto kit = FRG::Test::MakeKit();
    Result<DebugUtils> utils = DebugUtils::Load(kit->gpu.instance.Handle());
    REQUIRE_MESSAGE(utils, (utils ? "" : utils.GetError().Detail()));
    const VkDevice d = kit->gpu.device.Handle();
    Heard heard;
    std::optional<Listening> listening;
    listening.emplace(kit->gpu.instance.Handle(), heard);   // stops each mistake below in the layer: no driver sees one
    REQUIRE(listening->Ok());

    // A command buffer: a dispatch with no pipeline bound, on purpose (VUID-vkCmdDispatch-None-08606); recorded only.
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = kit->pool->Handle();
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    REQUIRE(vkAllocateCommandBuffers(d, &ai, &cmd) == VK_SUCCESS);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    REQUIRE(vkBeginCommandBuffer(cmd, &bi) == VK_SUCCESS);
    utils->Begin(cmd, "frame", {1.0f, 0.5f, 0.0f, 1.0f});
    utils->Begin(cmd, "upload");
    utils->Insert(cmd, "here");
    vkCmdDispatch(cmd, 1u, 1u, 1u);
    const Heard dispatch = heard;
    utils->End(cmd);
    utils->End(cmd);
    REQUIRE(vkEndCommandBuffer(cmd) == VK_SUCCESS);
    vkFreeCommandBuffers(d, kit->pool->Handle(), 1u, &cmd);

    // The queue: a submit with a fence already signalled, on purpose (VUID-vkQueueSubmit-fence-00063), inside the
    // queue's label, then after it ended; Listen stops both in the layer, so no driver is given a signalled fence.
    const VkQueue queue = kit->gpu.device.GraphicsQueue().Handle();
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VkFence fences[2]{};
    REQUIRE(vkCreateFence(d, &fci, nullptr, &fences[0]) == VK_SUCCESS);
    REQUIRE(vkCreateFence(d, &fci, nullptr, &fences[1]) == VK_SUCCESS);
    const VkSubmitInfo nothing{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    utils->BeginQueue(queue, "submit 7");
    const VkResult stoppedInside = vkQueueSubmit(queue, 1u, &nothing, fences[0]);
    (void)vkQueueWaitIdle(queue);
    const Heard inside = heard;
    utils->EndQueue(queue);
    const VkResult stoppedAfter = vkQueueSubmit(queue, 1u, &nothing, fences[1]);
    (void)vkQueueWaitIdle(queue);
    const Heard after = heard;
    vkDestroyFence(d, fences[0], nullptr);
    vkDestroyFence(d, fences[1], nullptr);
    listening.reset();

    REQUIRE_MESSAGE(dispatch.errors >= 1, "the layer did not report the dispatch with no pipeline at all");
    CHECK(Has(dispatch.commandBufferLabels, "upload"));
    CHECK(Has(dispatch.commandBufferLabels, "frame"));
    CHECK(Has(dispatch.commandBufferLabels, "here"));   // the point label, from Insert
    CHECK(dispatch.frameColour == std::array<float, 4>{1.0f, 0.5f, 0.0f, 1.0f});
    REQUIRE_MESSAGE(inside.errors > dispatch.errors, "the layer did not report the submit inside the queue's label");
    CHECK(inside.queueLabels == std::vector<std::string>{"submit 7"});
    REQUIRE_MESSAGE(after.errors > inside.errors, "the layer did not report the submit after the queue's label");
    CHECK(after.queueLabels.empty());
    CHECK_MESSAGE(stoppedInside == VK_ERROR_VALIDATION_FAILED_EXT, "the layer passed the submit with a signalled fence on to the driver");
    CHECK_MESSAGE(stoppedAfter == VK_ERROR_VALIDATION_FAILED_EXT, "the layer passed the submit with a signalled fence on to the driver");
}

FRG_TEST("A queue's labels may span command buffers, and each end needs one open",
         "The specification: begins and ends \"must be matched and balanced\" over a queue's submissions, and may be "
         "split across command buffers. Lesson 108 measured the layer (1.4.357) reporting an end with nothing open "
         "(01912) only when the command buffer is submitted, and a label left open not at all.",
         "One stack for the queue: a begin pushes; an end pops the innermost, or is a problem when nothing is open.")
{
    QueueLabels q;
    CHECK(q.Submit(std::array{LabelEvent{true, "frame"}, LabelEvent{true, "shadows"}}).empty());
    CHECK(q.Where() == "frame > shadows");
    CHECK(q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{true, "lighting"}}).empty());   // the next command buffer
    CHECK(q.Where() == "frame > lighting");
    CHECK(q.Open().size() == 2u);
    CHECK(q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{false, ""}}).empty());
    CHECK(q.Where().empty());
    const std::vector<std::string> extra = q.Submit(std::array{LabelEvent{false, ""}});
    REQUIRE(extra.size() == 1u);
    CHECK(Says(extra, "01912"));
    CHECK(q.Open().empty());
    // an end with none open is reported, and the rest of that command buffer still counts
    CHECK(q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{true, "post"}}).size() == 1u);
    CHECK(q.Where() == "post");
}

FRG_TEST("Only VK_ERROR_DEVICE_LOST means the device is lost",
         "After a lost device every call may fail, and code that mistakes another error for it gives up a device that "
         "still works.",
         "One comparison.")
{
    CHECK(IsDeviceLost(VK_ERROR_DEVICE_LOST));
    CHECK_FALSE(IsDeviceLost(VK_SUCCESS));
    CHECK_FALSE(IsDeviceLost(VK_TIMEOUT));
    CHECK_FALSE(IsDeviceLost(VK_ERROR_OUT_OF_DEVICE_MEMORY));
    CHECK_FALSE(IsDeviceLost(VK_ERROR_UNKNOWN));
}

FRG_TEST("A fault's address is a range, as precise as the device reports it",
         "The specification gives lower = reported & ~(precision - 1) and upper = reported | (precision - 1); the "
         "reported address may be more precise than the precision says, and is then only a hint.",
         "The two formulas; a precision of 0 taken as 1.")
{
    const AddressRange a = FaultAddressRange(0x10234u, 0x100u);
    CHECK(a.lower == 0x10200u);
    CHECK(a.upper == 0x102FFu);
    const AddressRange exact = FaultAddressRange(0x10234u, 1u);
    CHECK(exact.lower == 0x10234u);
    CHECK(exact.upper == 0x10234u);
    const AddressRange zero = FaultAddressRange(0x10234u, 0u);
    CHECK(zero.lower == 0x10234u);
    CHECK(zero.upper == 0x10234u);
    const AddressRange page = FaultAddressRange(0xFFFF'FFFF'FFFF'FFF0ull, 0x1000u);
    CHECK(page.lower == 0xFFFF'FFFF'FFFF'F000ull);
    CHECK(page.upper == 0xFFFF'FFFF'FFFF'FFFFull);
}

FRG_TEST("A fault is described by its addresses' types, ranges and buffers",
         "The course's GPU has no VK_EXT_device_fault, so the report is checked here from made-up values: what a "
         "person needs from one is which access failed, where, and in which of their buffers.",
         "The description; each address's type name, its range in hexadecimal and the known regions it overlaps; each "
         "vendor fault.")
{
    const std::array<VkDeviceFaultAddressInfoEXT, 2> addresses{
        Address(VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT, 0x20010u, 0x10u),
        Address(VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT, 0x90000u, 0x100u)};
    VkDeviceFaultVendorInfoEXT vendor{};
    std::strcpy(vendor.description, "shader core 3");
    vendor.vendorFaultCode = 0x2Au;
    vendor.vendorFaultData = 0x7u;
    const std::array<KnownRegion, 2> regions{KnownRegion{"particles", 0x20000u, 0x100u}, KnownRegion{"lights", 0x30000u, 0x100u}};
    const std::vector<std::string> lines = DescribeFault("a page fault", addresses, std::span(&vendor, 1u), regions);
    REQUIRE(lines.size() == 4u);
    CHECK(lines[0] == "device fault: a page fault");
    CHECK(lines[1] == "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles'");
    CHECK(lines[2] == "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT 0x90000 to 0x900ff, in no known buffer");
    CHECK(lines[3] == "vendor fault: shader core 3, code 0x2a, data 0x7");
    const std::array<KnownRegion, 1> edge{KnownRegion{"just before", 0x1FF00u, 0x111u}};   // its last byte is 0x20010
    CHECK(Says(DescribeFault("x", std::span(addresses.data(), 1u), {}, edge), "'just before'"));
    const std::array<KnownRegion, 1> later{KnownRegion{"later in the range", 0x20018u, 0x8u}};   // not the reported address
    CHECK(Says(DescribeFault("x", std::span(addresses.data(), 1u), {}, later), "'later in the range'"));
    // every region the range overlaps, in order; a region of size 0 overlaps nothing, even inside the range
    const std::array<KnownRegion, 3> three{KnownRegion{"particles", 0x20000u, 0x100u}, KnownRegion{"empty", 0x20018u, 0u},
                                           KnownRegion{"sparks", 0x20010u, 0x4u}};
    CHECK(DescribeFault("x", std::span(addresses.data(), 1u), {}, three)[1] ==
          "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles', 'sparks'");
    // the last page of the address space: address + size would wrap to 0
    const std::array<VkDeviceFaultAddressInfoEXT, 1> top{Address(VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT, 0xFFFF'FFFF'FFFF'FF00ull, 0x10u)};
    const std::array<KnownRegion, 1> last{KnownRegion{"the last page", 0xFFFF'FFFF'FFFF'F000ull, 0x1000u}};
    CHECK(Says(DescribeFault("x", top, {}, last), "'the last page'"));
    // each of the seven types by its own name
    const std::array<std::pair<VkDeviceFaultAddressTypeEXT, const char*>, 7> types{{
        {VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT, "VK_DEVICE_FAULT_ADDRESS_TYPE_NONE_EXT"},
        {VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT, "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT"},
        {VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT, "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT"},
        {VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT, "VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT"},
        {VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_UNKNOWN_EXT, "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_UNKNOWN_EXT"},
        {VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_INVALID_EXT, "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_INVALID_EXT"},
        {VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT, "VK_DEVICE_FAULT_ADDRESS_TYPE_INSTRUCTION_POINTER_FAULT_EXT"}}};
    for (const auto& [type, name] : types)
    {
        const std::array<VkDeviceFaultAddressInfoEXT, 1> one{Address(type, 0x40000u, 0x1u)};
        CHECK(DescribeFault("x", one, {}, {})[1] == std::string(name) + " 0x40000 to 0x40000, in no known buffer");
    }
}

FRG_TEST("The device fault support is what Vulkan reports for it",
         "Lesson 108 measured the course's GPU without VK_EXT_device_fault: both features must then read false.",
         "The extension asked for by name; its feature structure in the pNext of vkGetPhysicalDeviceFeatures2, only "
         "with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_DEVICE_FAULT_EXTENSION_NAME) == 0;
        const DeviceFaultSupport s = QueryDeviceFault(p);
        CHECK(s.extension == has);
        if (has)
        {
            VkPhysicalDeviceFaultFeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
            vkGetPhysicalDeviceFeatures2(p, &f2);
            CHECK(s.deviceFault == (f.deviceFault == VK_TRUE));
            CHECK(s.deviceFaultVendorBinary == (f.deviceFaultVendorBinary == VK_TRUE));
        }
        else
            CHECK_FALSE((s.deviceFault || s.deviceFaultVendorBinary));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
