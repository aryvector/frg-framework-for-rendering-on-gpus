// Lesson 108's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 108 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Debug/Diagnostics.cpp), which is linked first, so the answer's
// definitions are what runs.
// Steps 7 and 9 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance, Device, MemoryAllocator, Buffer and CommandPool. The engine's messenger is given a
// callback that drops every message. Step 7's reports are read by a messenger of the trace's own, made as the label
// test makes its own (Test108Diagnostics.cpp, Listening): it keeps each error's objects and labels and returns VK_TRUE,
// so the layer stops each mistake before the driver, as in the tests. Set L108_SHOW=1 to print each report it keeps.
#include <Commands/Command.hpp>
#include <Debug/Diagnostics.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Core;
using namespace FRG::Debug;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

namespace
{
[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

// One error the layer reported, as the trace's messenger kept it.
struct Report
{
    std::string id;
    std::vector<std::string> objectNames;   // "" for an object with no name
    std::vector<std::string> cmdLabels;     // as the layer lists them
    std::vector<std::string> queueLabels;
    std::array<float, 4> frameColour{};     // the colour of the command buffer label "frame"
};
std::vector<Report>& Reports()
{
    static std::vector<Report> r;
    return r;
}

VKAPI_ATTR VkBool32 VKAPI_CALL Listen(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                      const VkDebugUtilsMessengerCallbackDataEXT* d, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    Report r;
    r.id = d->pMessageIdName ? d->pMessageIdName : "";
    for (uint32_t i = 0; i < d->objectCount; ++i) r.objectNames.emplace_back(d->pObjects[i].pObjectName ? d->pObjects[i].pObjectName : "");
    for (uint32_t i = 0; i < d->cmdBufLabelCount; ++i)
    {
        r.cmdLabels.emplace_back(d->pCmdBufLabels[i].pLabelName ? d->pCmdBufLabels[i].pLabelName : "");
        if (r.cmdLabels.back() == "frame") std::memcpy(r.frameColour.data(), d->pCmdBufLabels[i].color, sizeof(float) * 4u);
    }
    for (uint32_t i = 0; i < d->queueLabelCount; ++i)
        r.queueLabels.emplace_back(d->pQueueLabels[i].pLabelName ? d->pQueueLabels[i].pLabelName : "");
    if (std::getenv("L108_SHOW"))
    {
        std::printf("  report %s: objects", r.id.c_str());
        for (const std::string& n : r.objectNames) std::printf(" [%s]", n.c_str());
        std::printf("; cmd labels");
        for (const std::string& n : r.cmdLabels) std::printf(" [%s]", n.c_str());
        std::printf("; queue labels");
        for (const std::string& n : r.queueLabels) std::printf(" [%s]", n.c_str());
        std::printf("\n");
    }
    Reports().push_back(std::move(r));
    return VK_TRUE;
}

using Labels = std::vector<std::string>;

// The course's GPU through the engine: `instance`, made with validation, and `plain`, made without; a device on the
// first, an allocator, a 256-byte buffer that transfers may write, a command pool; the trace's messenger on `instance`.
// Never destroyed: the process ends after the traces.
struct Gpu
{
    Instance instance;
    Instance plain;
    Device device;
    std::optional<MemoryAllocator> allocator;
    std::optional<Buffer> buffer;
    std::optional<CommandPool> pool;
};
Gpu& G()
{
    static Gpu* g = [] {
        auto instance = InstanceBuilder()
                            .SetApplicationName("lesson 108 traces")
                            .SetValidation(true)
                            .SetDebugCallback([](MessageSeverity, const char*) {})
                            .Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto plain = InstanceBuilder().SetApplicationName("lesson 108 traces, no validation").SetValidation(false).Build();
        if (!plain) Stop("no plain instance", plain.GetError().Detail());
        auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!device) Stop("no device", device.GetError().Detail());
        auto* p = new Gpu{std::move(instance).Value(), std::move(plain).Value(), std::move(device).Value(), {}, {}, {}};
        auto allocator = MemoryAllocator::Create(p->device);
        if (!allocator) Stop("no allocator", allocator.GetError().Detail());
        p->allocator.emplace(std::move(allocator).Value());
        auto buffer = BufferBuilder()
                          .SetSize(256u)
                          .AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                          .SetMemory(MemoryUsage::HostVisible)
                          .Build(p->device, *p->allocator);
        if (!buffer) Stop("no buffer", buffer.GetError().Detail());
        p->buffer.emplace(std::move(buffer).Value());
        CommandPoolDesc desc;
        desc.queueFamily = p->device.GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(p->device, desc);
        if (!pool) Stop("no pool", pool.GetError().Detail());
        p->pool.emplace(std::move(pool).Value());
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = Listen;
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(p->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
        VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
        if (!create || create(p->instance.Handle(), &mi, nullptr, &messenger) != VK_SUCCESS) Stop("no messenger", "");
        return p;
    }();
    return *g;
}

VkCommandBuffer Recording()   // a new primary command buffer, begun
{
    auto cmd = G().pool->AllocatePrimary();
    if (!cmd) Stop("no command buffer", cmd.GetError().Detail());
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    if (vkBeginCommandBuffer(*cmd, &bi) != VK_SUCCESS) Stop("vkBeginCommandBuffer failed", "");
    return *cmd;
}

VkDeviceFaultAddressInfoEXT Address(VkDeviceFaultAddressTypeEXT type, VkDeviceAddress reported, VkDeviceSize precision)
{
    VkDeviceFaultAddressInfoEXT a{};
    a.addressType = type;
    a.reportedAddress = reported;
    a.addressPrecision = precision;
    return a;
}

bool Has(const std::vector<std::string>& lines, const char* text)
{
    for (const std::string& l : lines)
        if (l.find(text) != std::string::npos) return true;
    return false;
}
} // namespace

// ---- Step 7

TRACE(step7)
{
    Instance& plain = G().plain;                                                                  //~
    Instance& instance = G().instance;                                                            //~
    Device& device = G().device;                                                                  //~
    Buffer& buffer = *G().buffer;                                                                 //~
    VkCommandBuffer cmd = Recording();                                                            //~
    Reports().clear();                                                                            //~
    Result<DebugUtils> none = DebugUtils::Load(plain.Handle());       // none: an error, FeatureUnsupported
    CHECK(!none && none.GetError().Code() == ErrorCode::FeatureUnsupported);
    WRONG("load_no_check", bool(none));
    Result<DebugUtils> utils = DebugUtils::Load(instance.Handle());   // utils: the six commands
    CHECK(bool(utils));   // a value; each of the six is then used and its effect checked: Name, Begin, Insert, End here, BeginQueue, EndQueue in step7_queue
    uint64_t number = reinterpret_cast<uint64_t>(buffer.Handle());    // the buffer's handle, as a number
    VkResult named = utils->Name(device.Handle(), VK_OBJECT_TYPE_BUFFER, number, "particles");
                                                                      // named: VK_SUCCESS; no report
    CHECK(named == VK_SUCCESS && Reports().empty());
    WRONG("type_ignored", named == VK_ERROR_VALIDATION_FAILED_EXT && Reports().size() == 1u &&
                              Reports()[0].id == "VUID-vkSetDebugUtilsObjectNameEXT-pNameInfo-02587");
    WRONG("result_dropped", named == VK_SUCCESS && Reports().empty());
    utils->Begin(cmd, "frame", {1.0f, 0.5f, 0.0f, 1.0f});             // cmd: "frame" begun, in (1, 0.5, 0, 1)
    utils->Begin(cmd, "upload");                                      // cmd: "upload" begun inside it
    utils->Insert(cmd, "here");                                       // cmd: the point "here"
    const size_t before = Reports().size();                                                       //~
    vkCmdFillBuffer(cmd, buffer.Handle(), 2u, 16u, 0u);               // reported: objects cmd and "particles",
                                                                      // labels "here", "upload", "frame"
    const Report fill = Reports().back();                                                         //~
    CHECK(Reports().size() == before + 1u && fill.id == "VUID-vkCmdFillBuffer-dstOffset-00025");
    CHECK((fill.objectNames == Labels{"", "particles"}));
    CHECK((fill.cmdLabels == Labels{"here", "upload", "frame"}));
    CHECK((fill.frameColour == std::array<float, 4>{1.0f, 0.5f, 0.0f, 1.0f}));
    WRONG("name_never", (fill.objectNames == Labels{"", ""}));
    WRONG("type_ignored", (fill.objectNames == Labels{"", ""}));
    WRONG("colour_ignored", (fill.frameColour == std::array<float, 4>{}));
    WRONG("insert_never", (fill.cmdLabels == Labels{"upload", "frame"}));
    utils->End(cmd);                                                  // cmd: "upload" ended
    utils->End(cmd);                                                  // cmd: "frame" ended
    vkCmdFillBuffer(cmd, buffer.Handle(), 2u, 16u, 0u);               // reported again: no labels
    const Report again = Reports().back();                                                        //~
    CHECK(Reports().size() == before + 2u && again.id == fill.id && again.cmdLabels.empty());
    WRONG("end_never", (again.cmdLabels == Labels{"here", "upload", "frame"}));
    vkEndCommandBuffer(cmd);                                                                      //~
}

TRACE(step7_queue)
{
    Device& device = G().device;                                                                  //~
    Result<DebugUtils> utils = DebugUtils::Load(G().instance.Handle());                          //~
    VkQueue queue = device.GraphicsQueue().Handle();                                              //~
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};                                   //~
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;                                                     //~
    VkFence signalled = VK_NULL_HANDLE;                                                           //~
    vkCreateFence(device.Handle(), &fci, nullptr, &signalled);                                    //~
    const VkSubmitInfo nothing{VK_STRUCTURE_TYPE_SUBMIT_INFO};                                    //~
    Reports().clear();                                                                            //~
    utils->BeginQueue(queue, "submit 7");                             // the queue: "submit 7" begun
    VkResult s = vkQueueSubmit(queue, 1u, &nothing, signalled);       // reported: the queue's label "submit 7";
                                                                      // s: VK_ERROR_VALIDATION_FAILED_EXT
    const Report inside = Reports().back();                                                       //~
    CHECK(Reports().size() == 1u && inside.id == "VUID-vkQueueSubmit-fence-00063");
    CHECK((inside.queueLabels == Labels{"submit 7"} && s == VK_ERROR_VALIDATION_FAILED_EXT));
    WRONG("queue_begin_never", inside.queueLabels.empty());
    utils->EndQueue(queue);                                           // the queue: "submit 7" ended
    s = vkQueueSubmit(queue, 1u, &nothing, signalled);                // reported again: no queue label
    const Report after = Reports().back();                                                        //~
    CHECK(Reports().size() == 2u && after.id == inside.id && after.queueLabels.empty());
    CHECK(s == VK_ERROR_VALIDATION_FAILED_EXT);
    WRONG("queue_end_never", (after.queueLabels == Labels{"submit 7"}));
    vkQueueWaitIdle(queue);                                                                       //~
    vkDestroyFence(device.Handle(), signalled, nullptr);                                          //~
}

TRACE(byhand_step7)
{
    // Load without its check: `none` holds a DebugUtils of null pointers, no error (the trace's WRONG load_no_check).
    // The name given with VK_OBJECT_TYPE_UNKNOWN: one report at the Name line, 02587, and the call stopped.
    Instance& instance = G().instance;
    Device& device = G().device;
    Buffer& buffer = *G().buffer;
    Result<DebugUtils> utils = DebugUtils::Load(instance.Handle());
    CHECK(bool(utils));
    Reports().clear();
    const uint64_t number = reinterpret_cast<uint64_t>(buffer.Handle());
    const VkResult r = utils->Name(device.Handle(), VK_OBJECT_TYPE_BUFFER, number, "particles");
    CHECK(r == VK_SUCCESS && Reports().empty());
    WRONG("type_ignored", r == VK_ERROR_VALIDATION_FAILED_EXT && Reports().size() == 1u &&
                              Reports()[0].id == "VUID-vkSetDebugUtilsObjectNameEXT-pNameInfo-02587");
}

// ---- Step 8

TRACE(step8)
{
    QueueLabels q;
    std::vector<std::string> p;
    p = q.Submit(std::array{LabelEvent{true, "frame"}, LabelEvent{true, "shadows"}});
                                              // p: empty; q.Where(): "frame > shadows"
    CHECK(p.empty() && q.Where() == "frame > shadows");
    WRONG("open_reported", p.size() == 1u);
    WRONG("innermost_first", q.Where() == "shadows > frame");
    p = q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{true, "lighting"}});
                                              // p: empty; q.Where(): "frame > lighting"
    CHECK(p.empty() && q.Where() == "frame > lighting");
    WRONG("stack_per_cb", p.size() == 1u && q.Where() == "lighting");
    WRONG("outermost_ended", q.Where() == "shadows > lighting");
    p = q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{false, ""}});
                                              // p: empty; q.Where(): ""
    CHECK(p.empty() && q.Where().empty());
    p = q.Submit(std::array{LabelEvent{false, ""}});
                                              // p: one problem, naming 01912; q.Where(): ""
    CHECK(p == std::vector<std::string>{"a label ended with none open on the queue (VUID-vkCmdEndDebugUtilsLabelEXT-commandBuffer-01912)"});
    CHECK(q.Where().empty());
    WRONG("unmatched_not_reported", p.empty());
    bool lost = IsDeviceLost(VK_ERROR_DEVICE_LOST);   // lost: true
    CHECK(lost);
}

TRACE(byhand_step8)
{
    // the table: an end with none open, then a begin, in one command buffer
    QueueLabels q;
    const std::vector<std::string> p = q.Submit(std::array{LabelEvent{false, ""}, LabelEvent{true, "post"}});
    CHECK(p.size() == 1u && q.Where() == "post");
    WRONG("break_after_unmatched", p.size() == 1u && q.Where().empty());
    // the table: the other results
    CHECK(!IsDeviceLost(VK_SUCCESS) && !IsDeviceLost(VK_TIMEOUT) && !IsDeviceLost(VK_ERROR_OUT_OF_DEVICE_MEMORY) &&
          !IsDeviceLost(VK_ERROR_UNKNOWN));
    CHECK(VK_TIMEOUT == 2);   // By hand: VK_TIMEOUT is no error
    WRONG("any_error", !IsDeviceLost(VK_SUCCESS) && !IsDeviceLost(VK_TIMEOUT) &&
                           IsDeviceLost(VK_ERROR_OUT_OF_DEVICE_MEMORY) && IsDeviceLost(VK_ERROR_UNKNOWN));
    // By hand: a stack cleared at each Submit, on the trace's second command buffer
    QueueLabels s;
    (void)s.Submit(std::array{LabelEvent{true, "frame"}, LabelEvent{true, "shadows"}});
    const std::vector<std::string> second = s.Submit(std::array{LabelEvent{false, ""}, LabelEvent{true, "lighting"}});
    CHECK(second.empty() && s.Where() == "frame > lighting");
    WRONG("stack_per_cb", second.size() == 1u && s.Where() == "lighting");
    // By hand: a region left open is no problem, so the first submission gives none
    QueueLabels t;
    CHECK(t.Submit(std::array{LabelEvent{true, "frame"}}).empty() && t.Open() == std::vector<std::string>{"frame"});
}

// ---- Step 9

TRACE(step9)
{
    Device& device = G().device;                                                                  //~
    const std::array<VkDeviceFaultAddressInfoEXT, 2> addresses{                                   //~
        Address(VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT, 0x20010u, 0x10u),                  //~
        Address(VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT, 0x90000u, 0x100u)};               //~
    VkDeviceFaultVendorInfoEXT vendor{};                                                          //~
    std::strcpy(vendor.description, "shader core 3");                                             //~
    vendor.vendorFaultCode = 0x2Au;                                                               //~
    vendor.vendorFaultData = 0x7u;                                                                //~
    const std::array<KnownRegion, 2> regions{KnownRegion{"particles", 0x20000u, 0x100u},          //~
                                             KnownRegion{"lights", 0x30000u, 0x100u}};            //~
    DeviceFaultSupport s = QueryDeviceFault(device.PhysicalHandle());   // s: all three false
    CHECK(!s.extension && !s.deviceFault && !s.deviceFaultVendorBinary);
    WRONG("ext_never_found", !s.extension && !s.deviceFault && !s.deviceFaultVendorBinary);
    WRONG("features_without_ext", !s.extension && !s.deviceFault && !s.deviceFaultVendorBinary);
    AddressRange r = FaultAddressRange(0x20010u, 0x10u);                // r: 0x20010 to 0x2001f
    CHECK(r.lower == 0x20010u && r.upper == 0x2001Fu);
    WRONG("upper_by_adding", r.upper == 0x20020u);
    std::vector<std::string> lines = DescribeFault("a page fault", addresses, std::span(&vendor, 1u), regions);
    // lines[0]: "device fault: a page fault"
    // lines[1]: "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles'"
    // lines[2]: "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT 0x90000 to 0x900ff, in no known buffer"
    // lines[3]: "vendor fault: shader core 3, code 0x2a, data 0x7"
    CHECK(lines.size() == 4u && lines[0] == "device fault: a page fault");
    CHECK(lines[1] == "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles'");
    CHECK(lines[2] == "VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT 0x90000 to 0x900ff, in no known buffer");
    CHECK(lines[3] == "vendor fault: shader core 3, code 0x2a, data 0x7");
    WRONG("no_prefix", lines[0] == "a page fault");
    WRONG("decimal", lines[1] == "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x131088 to 0x131103, in 'particles'");
    WRONG("vendor_dropped", lines.size() == 3u);
}

TRACE(byhand_step9)
{
    const VkDeviceFaultAddressInfoEXT read = Address(VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT, 0x20010u, 0x10u);
    const std::span<const VkDeviceFaultAddressInfoEXT> one(&read, 1u);
    // the range table
    const AddressRange a = FaultAddressRange(0x10234u, 0x100u);
    CHECK(a.lower == 0x10200u && a.upper == 0x102FFu);
    WRONG("reported_as_lower", a.lower == 0x10234u && a.upper == 0x102FFu);
    WRONG("upper_by_adding", a.lower == 0x10200u && a.upper == 0x10300u);
    const AddressRange exact = FaultAddressRange(0x10234u, 1u);
    CHECK(exact.lower == 0x10234u && exact.upper == 0x10234u);
    const AddressRange zero = FaultAddressRange(0x10234u, 0u);
    CHECK(zero.lower == 0x10234u && zero.upper == 0x10234u);
    WRONG("precision0_kept", zero.lower == 0u && zero.upper == 0xFFFF'FFFF'FFFF'FFFFull);
    const AddressRange page = FaultAddressRange(0xFFFF'FFFF'FFFF'FFF0ull, 0x1000u);
    CHECK(page.lower == 0xFFFF'FFFF'FFFF'F000ull && page.upper == 0xFFFF'FFFF'FFFF'FFFFull);
    // the regions table: a region whose last byte is the range's first
    const std::array<KnownRegion, 1> edge{KnownRegion{"just before", 0x1FF00u, 0x111u}};
    CHECK(0x1FF00u + (0x111u - 1u) == 0x20010u);
    CHECK(DescribeFault("x", one, {}, edge)[1] == "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'just before'");
    WRONG("last_byte_lt", Has(DescribeFault("x", one, {}, edge), "in no known buffer"));
    // a region inside the range, past the reported address
    const std::array<KnownRegion, 1> later{KnownRegion{"later", 0x20018u, 0x8u}};
    CHECK(Has(DescribeFault("x", one, {}, later), "in 'later'"));
    WRONG("by_reported_only", Has(DescribeFault("x", one, {}, later), "in no known buffer"));
    WRONG("by_reported_only", Has(DescribeFault("x", one, {}, edge), "in 'just before'"));   // unchanged
    // three regions, one of size 0 inside the range
    const std::array<KnownRegion, 3> three{KnownRegion{"particles", 0x20000u, 0x100u}, KnownRegion{"empty", 0x20018u, 0u},
                                           KnownRegion{"sparks", 0x20010u, 0x4u}};
    WRONG("by_reported_only", DescribeFault("x", one, {}, three)[1] ==
                                  "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles', 'sparks'");   // unchanged
    CHECK(DescribeFault("x", one, {}, three)[1] ==
          "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles', 'sparks'");
    WRONG("size0", DescribeFault("x", one, {}, three)[1] ==
                       "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles', 'empty', 'sparks'");
    WRONG("only_first_region", DescribeFault("x", one, {}, three)[1] ==
                                   "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x20010 to 0x2001f, in 'particles'");
    CHECK(0x20018u + (0u - 1u) == 0x20017u);   // one less than 0, as a 32-bit unsigned, wraps; as a VkDeviceSize too
    CHECK(VkDeviceSize{0x20018u} + (VkDeviceSize{0u} - 1u) == VkDeviceSize{0x20017u});
    // the last page of the address space
    const VkDeviceFaultAddressInfoEXT top = Address(VK_DEVICE_FAULT_ADDRESS_TYPE_WRITE_INVALID_EXT, 0xFFFF'FFFF'FFFF'FF00ull, 0x10u);
    const std::array<KnownRegion, 1> last{KnownRegion{"the last page", 0xFFFF'FFFF'FFFF'F000ull, 0x1000u}};
    CHECK(Has(DescribeFault("x", std::span(&top, 1u), {}, last), "in 'the last page'"));
    CHECK(VkDeviceAddress{0xFFFF'FFFF'FFFF'F000ull} + VkDeviceSize{0x1000u} == 0u);
    WRONG("end_by_size", Has(DescribeFault("x", std::span(&top, 1u), {}, last), "in no known buffer"));
    WRONG("by_reported_only", Has(DescribeFault("x", std::span(&top, 1u), {}, last), "in no known buffer"));
    // the type names: EXECUTE_INVALID by its own name; a value outside the seven
    const VkDeviceFaultAddressInfoEXT exec = Address(VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT, 0x40000u, 1u);
    CHECK(DescribeFault("x", std::span(&exec, 1u), {}, {})[1] ==
          "VK_DEVICE_FAULT_ADDRESS_TYPE_EXECUTE_INVALID_EXT 0x40000 to 0x40000, in no known buffer");
    WRONG("execute_as_read", DescribeFault("x", std::span(&exec, 1u), {}, {})[1] ==
                                 "VK_DEVICE_FAULT_ADDRESS_TYPE_READ_INVALID_EXT 0x40000 to 0x40000, in no known buffer");
    const VkDeviceFaultAddressInfoEXT odd = Address(static_cast<VkDeviceFaultAddressTypeEXT>(99), 0x40000u, 1u);
    CHECK(DescribeFault("x", std::span(&odd, 1u), {}, {})[1] ==
          "an address type this framework does not know 0x40000 to 0x40000, in no known buffer");
    // decimal: 0x2001f is 131103, 0x20010 is 131088
    CHECK(0x2001Fu == 131103u && 0x20010u == 131088u);
}
