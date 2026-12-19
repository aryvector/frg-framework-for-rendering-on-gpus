// Lesson 15's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 15 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// They run the lesson's own answer (answer/src, linked before the reference engine, which gives the earlier lessons'
// code); the GPU traces run on this machine's lavapipe (llvmpipe, Vulkan 1.4.318), with the validation layer the loader
// finds (its version printed first), through the engine's own Instance, Device, MemoryAllocator and CommandPool. They run
// as an app does, under FRG's messenger, which returns VK_FALSE: a reported call goes on. Where the page gives the tests'
// result too, g_stopReported makes KeepNames return VK_TRUE, as the tests' StopReportedCalls (GpuDevice.hpp) does.
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;

// ---- calls counted from outside: these definitions take the place of the loader's for the calls refimpl.o makes, and
// each forwards to the real function, which vkGetDeviceProcAddr gives.
static int g_addressCalls = 0;
extern "C" VKAPI_ATTR VkDeviceAddress VKAPI_CALL vkGetBufferDeviceAddress(VkDevice device, const VkBufferDeviceAddressInfo* info)
{
    ++g_addressCalls;
    const auto real = reinterpret_cast<PFN_vkGetBufferDeviceAddress>(vkGetDeviceProcAddr(device, "vkGetBufferDeviceAddress"));
    return real(device, info);
}

static std::vector<VkBuffer> g_destroyedBuffers;
extern "C" VKAPI_ATTR void VKAPI_CALL vkDestroyBuffer(VkDevice device, VkBuffer buffer, const VkAllocationCallbacks* callbacks)
{
    g_destroyedBuffers.push_back(buffer);
    const auto real = reinterpret_cast<PFN_vkDestroyBuffer>(vkGetDeviceProcAddr(device, "vkDestroyBuffer"));
    real(device, buffer, callbacks);
}
static bool Destroyed(VkBuffer b) { return std::find(g_destroyedBuffers.begin(), g_destroyedBuffers.end(), b) != g_destroyedBuffers.end(); }

// ---- a messenger of the traces' own, beside FRG's: it keeps the object names of the last error the layer reports
static std::vector<std::string> g_lastNames;
static std::string g_lastText;
static const char* g_reportFile = nullptr;   // in a child process: one byte is added to this file for each 02588 report
static bool g_stopReported = false;   // true: answer as the tests' messenger does, VK_TRUE, so a reported call stops
static VKAPI_ATTR VkBool32 VKAPI_CALL KeepNames(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                                const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_lastNames.clear();
    for (uint32_t i = 0; i < data->objectCount; ++i)
        g_lastNames.push_back(data->pObjects[i].pObjectName ? data->pObjects[i].pObjectName : "");
    g_lastText = data->pMessage ? data->pMessage : "";
    if (g_reportFile && g_lastText.find("VUID-vkSetDebugUtilsObjectNameEXT-pNameInfo-02588") != std::string::npos)
        if (FILE* f = std::fopen(g_reportFile, "ab")) { std::fputc('r', f); std::fclose(f); }   // closed: kept if the process then dies
    return g_stopReported ? VK_TRUE : VK_FALSE;   // VK_FALSE as FRG's messenger, VK_TRUE as the tests'
}

// ---- what every GPU trace has: the tests' Kit (frg/tests/Test15Buffer.cpp), the device made in place first
struct Kit
{
    Instance instance;   // first: destroyed last
    Device   device;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
    VkDebugUtilsMessengerEXT       names{VK_NULL_HANDLE};
    ~Kit()
    {
        pool.reset();
        allocator.reset();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (names && destroy) destroy(instance.Handle(), names, nullptr);
    }
};
static Kit* g_kit = nullptr;   // the kit MakeBuffer uses: the last one made
static std::unique_ptr<Kit> MakeKit(bool deviceAddresses = false)
{
    static bool printed = false;
    if (!printed) {
        printed = true;
        uint32_t n = 0; vkEnumerateInstanceLayerProperties(&n, nullptr);
        std::vector<VkLayerProperties> layers(n); vkEnumerateInstanceLayerProperties(&n, layers.data());
        for (const VkLayerProperties& l : layers)
            if (!std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation"))
                std::printf("  layer %s, spec version %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    }
    auto instance = InstanceBuilder().SetApplicationName("lesson 15 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (deviceAddresses) builder.SetBufferDeviceAddress(true);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt, std::nullopt});
    kit->allocator.emplace(AllocatorBuilder().SetDeviceAddresses(deviceAddresses).Build(kit->device).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->device.GraphicsQueue().FamilyIndex();
    kit->pool.emplace(CommandPool::Create(kit->device, desc).Value());
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = KeepNames;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->names);
    g_kit = kit.get();
    return kit;
}
#define KIT(...)                                                                    \
    auto kit = MakeKit(__VA_ARGS__);                                                \
    [[maybe_unused]] const Device& device = kit->device;                            \
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator;                  \
    [[maybe_unused]] CommandPool& pool = *kit->pool

// The page's MakeBuffer: BufferBuilder with that size, usage and memory, then Build, then Value(), as the tests' helper.
static Buffer MakeBuffer(VkDeviceSize size, VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                         MemoryUsage memory = MemoryUsage::HostVisible)
{
    return BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(g_kit->device, *g_kit->allocator).Value();
}

// One memory barrier: the copies and fills before it made visible to what comes after (the tests' Barrier).
static void Barrier(VkCommandBuffer cb, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
                    VkAccessFlags2 dstAccess)
{
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = srcStage; barrier.srcAccessMask = srcAccess;
    barrier.dstStageMask = dstStage; barrier.dstAccessMask = dstAccess;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1u; dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cb, &dependency);
}
// What the GPU finds in a buffer: copied by the GPU into a host-visible buffer, then read (the tests' ReadBack).
static std::vector<uint32_t> ReadBack(const Buffer& source, uint32_t words)
{
    Buffer target = MakeBuffer(words * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    auto ran = ImmediateSubmit(g_kit->device, *g_kit->pool, [&](VkCommandBuffer cb) {
        Barrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        const VkBufferCopy region{0u, 0u, words * 4u};
        vkCmdCopyBuffer(cb, source.Handle(), target.Handle(), 1u, &region);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    std::vector<uint32_t> out(words);
    if (ran) std::memcpy(out.data(), target.MappedData(), words * 4u);
    return out;
}
// The names the layer's report lists for a buffer: a fill at offset 2 (a fill's offset must be a multiple of 4) recorded
// into a command buffer of its own, never submitted. Also says whether a report came at all.
static std::vector<std::string> NamesInReport(VkBuffer buffer)
{
    g_lastNames.clear();
    VkCommandBuffer cb = g_kit->pool->AllocatePrimary().Value();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cb, &begin);
    vkCmdFillBuffer(cb, buffer, 2u, 4u, 0u);
    vkEndCommandBuffer(cb);
    vkFreeCommandBuffers(g_kit->device.Handle(), g_kit->pool->Handle(), 1u, &cb);
    return g_lastNames;
}
// A null handle named, in a child process of its own: whether the layer reported 02588, and whether the process then
// died of an access violation, exception 0xC0000005 (FRG's messenger lets the call go on to the driver). The child is
// this program started again with FRG_TRACE_NULLNAME_CHILD set ("app" or "tests") and FRG_TRACE_REPORT_FILE naming the
// file its messenger marks; byhand_step11_child, registered first, sees the variable, names the null handle and exits.
// Not _spawnve (Lesson 10's traces: the UCRT's environment block can crash it): CreateProcessA, which, given no block,
// passes this process's own environment, _putenv_s's changes included.
struct ChildResult { bool reported = false; bool crashed = false; };
static ChildResult NullNameInChild(bool stopReported)
{
    char* self = nullptr;
    _get_pgmptr(&self);
    char folder[MAX_PATH], file[MAX_PATH];
    if (!GetTempPathA(MAX_PATH, folder) || !GetTempFileNameA(folder, "t15", 0u, file)) return {};   // makes it, empty
    _putenv_s("FRG_TRACE_NULLNAME_CHILD", stopReported ? "tests" : "app");
    _putenv_s("FRG_TRACE_REPORT_FILE", file);
    std::fflush(stdout);
    std::string line = std::string("\"") + self + "\"";
    STARTUPINFOA si{}; si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    DWORD code = 1;
    if (CreateProcessA(self, line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    }
    _putenv_s("FRG_TRACE_NULLNAME_CHILD", "");                 // "" removes the variable
    _putenv_s("FRG_TRACE_REPORT_FILE", "");
    ChildResult r;
    if (FILE* f = std::fopen(file, "rb")) { r.reported = std::fgetc(f) == 'r'; std::fclose(f); }
    std::remove(file);
    r.crashed = code == 0xC0000005u;                           // EXCEPTION_ACCESS_VIOLATION
    std::printf("  name_null_handle child, %s messenger: reported %d, crashed %d (exit code 0x%08lX)\n",
                stopReported ? "the tests'" : "FRG's", int(r.reported), int(r.crashed), static_cast<unsigned long>(code));
    return r;
}
static bool Has(const std::vector<std::string>& v, const std::string& n) { return std::find(v.begin(), v.end(), n) != v.end(); }
static bool IsVariant(const char* v) { return std::strcmp(::trace::Variant(), v) == 0; }

// ---- a log sink for the lines a trace claims
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::AddSink(sink); }
    ~Captured() { Log::ClearSinks(); Log::Reset(); }
    size_t Count(LogLevel level) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records()) n += r.level == level;
        return n;
    }
    bool Has(LogLevel level, const std::string& category, const std::string& text) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.level == level && r.category == category && r.message == text) return true;
        return false;
    }
};

// Step 11's null handle, the child's side (NullNameInChild): only in the process started with FRG_TRACE_NULLNAME_CHILD.
TRACE(byhand_step11_child)
{
    const char* mode = std::getenv("FRG_TRACE_NULLNAME_CHILD");
    if (!mode) return;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);   // a crash ends the process, with no window to wait on
    KIT();
    g_reportFile = std::getenv("FRG_TRACE_REPORT_FILE");
    g_stopReported = std::strcmp(mode, "tests") == 0;
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, 0u, "nothing");
    std::_Exit(0);
}

// =====================================================================================================================
// Step 2: the edges, by numbers
TRACE(byhand_step2_edges)
{
    const uint64_t size = 256u;
    CHECK(100u + 200u > size && 200u > size - 100u);                 // 200 bytes at 100 end at 300: past 256
    const uint64_t huge = UINT64_MAX - 8u;
    CHECK(16u + huge == 7u);                                         // the sum wraps round to 7
    CHECK(huge > size - 16u);                                        // what is left after 16 is 240: refused
    CHECK(0u <= size - 256u);                                        // 0 bytes at 256: room for 0 bytes
}

// Step 3: one buffer's memory requirements on this machine (the table), and that the memory has one type
TRACE(byhand_step3_requirements)
{
    KIT();
    VkBufferCreateInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size = 1000; bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    VkBuffer buffer = VK_NULL_HANDLE;
    const VkResult created = vkCreateBuffer(device.Handle(), &bi, nullptr, &buffer);
    CHECK(created == VK_SUCCESS);
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(device.Handle(), buffer, &req);
    std::printf("  step 3: size %llu alignment %llu bits 0x%x\n", (unsigned long long)req.size, (unsigned long long)req.alignment, req.memoryTypeBits);
    CHECK(req.size == 1000 && req.alignment == 64 && req.memoryTypeBits == 0x1);
    vkDestroyBuffer(device.Handle(), buffer, nullptr);
    VkPhysicalDeviceMemoryProperties mp{};
    vkGetPhysicalDeviceMemoryProperties(device.PhysicalHandle(), &mp);
    CHECK(mp.memoryTypeCount == 1u && mp.memoryTypes[0].propertyFlags == 0xfu);
}

// =====================================================================================================================
// Step 9: ChooseUploadPath
TRACE(step9_routes)
{
    UploadQuery q{.hostVisible = false, .bufferSize = 1024u, .byteCount = 256u, .offset = 0u, .canTransfer = true};
    UploadPath p = ChooseUploadPath(q);   // Staging: the CPU cannot see the memory, and a copy can reach it
    CHECK(p == UploadPath::Staging);
    q.hostVisible = true;
    p = ChooseUploadPath(q);              // Direct: the CPU writes it through the mapping
    CHECK(p == UploadPath::Direct);
    q.offset = 900u;
    p = ChooseUploadPath(q);              // Rejected: 256 bytes from 900 would end at 1156, past 1024
    CHECK(p == UploadPath::Rejected);
}

// Step 9's table of further cases, row by row, and its By-hand answers
static UploadPath Route(bool hostVisible, uint64_t size, uint64_t count, uint64_t offset, bool canTransfer)
{
    return ChooseUploadPath({.hostVisible = hostVisible, .bufferSize = size, .byteCount = count, .offset = offset, .canTransfer = canTransfer});
}
TRACE(byhand_step9_table)
{
    CHECK(Route(true, 256, 512, 0, true) == UploadPath::Rejected);
    CHECK(Route(true, 256, 200, 100, true) == UploadPath::Rejected);
    CHECK(Route(true, 256, 156, 100, true) == UploadPath::Direct);
    CHECK(Route(true, 256, UINT64_MAX - 8u, 16, true) == UploadPath::Rejected);
    CHECK(Route(true, 256, 256, 0, true) == UploadPath::Direct);
    CHECK(Route(false, 256, 256, 0, true) == UploadPath::Staging);
    CHECK(Route(false, 1024, 256, 0, false) == UploadPath::Rejected);
    CHECK(Route(true, 1024, 256, 0, false) == UploadPath::Direct);
    CHECK(Route(false, 1024, 0, 0, true) == UploadPath::Direct);
    CHECK(Route(true, 256, 0, 300, true) == UploadPath::Rejected);
    CHECK(Route(true, 256, 0, 256, true) == UploadPath::Direct);
    CHECK(Route(false, 1024, 0, 0, false) == UploadPath::Direct);   // By hand: 0 bytes, no transfer usage
    WRONG("route_sum", Route(true, 256, UINT64_MAX - 8u, 16, true) == UploadPath::Direct);
    WRONG("route_host_first", Route(true, 256, 512, 0, true) == UploadPath::Direct && Route(true, 256, 200, 100, true) == UploadPath::Direct && Route(true, 256, UINT64_MAX - 8u, 16, true) == UploadPath::Direct && Route(true, 256, 0, 300, true) == UploadPath::Direct);
    WRONG("route_host_first", Route(true, 256, 156, 100, true) == UploadPath::Direct && Route(true, 256, 256, 0, true) == UploadPath::Direct && Route(false, 256, 256, 0, true) == UploadPath::Staging && Route(false, 1024, 256, 0, false) == UploadPath::Rejected && Route(true, 1024, 256, 0, false) == UploadPath::Direct && Route(false, 1024, 0, 0, true) == UploadPath::Direct && Route(true, 256, 0, 256, true) == UploadPath::Direct);   // the other seven rows unchanged
    WRONG("route_empty_first", Route(true, 256, 0, 300, true) == UploadPath::Direct);
    WRONG("route_strict", Route(true, 256, 156, 100, true) == UploadPath::Rejected && Route(true, 256, 256, 0, true) == UploadPath::Rejected && Route(false, 256, 256, 0, true) == UploadPath::Rejected && Route(true, 256, 0, 256, true) == UploadPath::Rejected);
    WRONG("route_strict", Route(true, 256, 512, 0, true) == UploadPath::Rejected && Route(true, 256, 200, 100, true) == UploadPath::Rejected && Route(true, 256, UINT64_MAX - 8u, 16, true) == UploadPath::Rejected && Route(false, 1024, 256, 0, false) == UploadPath::Rejected && Route(true, 1024, 256, 0, false) == UploadPath::Direct && Route(false, 1024, 0, 0, true) == UploadPath::Direct && Route(true, 256, 0, 300, true) == UploadPath::Rejected);   // the other seven rows unchanged
}

// =====================================================================================================================
// Step 10: the builder
TRACE(step10_builder)
{
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });   // count each one, and carry on
    BufferBuilder builder;
    builder.SetSize(65536u);                                 // size 65536
    CHECK(builder.Desc().size == 65536u);
    builder.AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);     // usage VERTEX_BUFFER
    CHECK(builder.Desc().usage == VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    builder.AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT);      // usage VERTEX_BUFFER | TRANSFER_DST
    CHECK(builder.Desc().usage == (VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT));
    WRONG("usage_replaced", builder.Desc().usage == VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    builder.SetSize(0u);                                     // assertions 1. size still 65536
    CHECK(assertions == 1 && builder.Desc().size == 65536u);
    builder.AddQueueFamily(0u);                              // queueFamilies {0}
    CHECK(builder.Desc().queueFamilies == std::vector<uint32_t>{0u});
    builder.AddQueueFamily(0u);                              // assertions 2. still {0}
    CHECK(assertions == 2 && builder.Desc().queueFamilies == std::vector<uint32_t>{0u});
    builder.AddQueueFamily(2u);                              // queueFamilies {0, 2}
    CHECK(builder.Desc().queueFamilies == (std::vector<uint32_t>{0u, 2u}));
    SetAssertHandler(nullptr);                               // the default handler again
}

// Step 10: the create info
TRACE(step10_create_info)
{
    VkBufferOpaqueCaptureAddressCreateInfo capture{};    // a structure of yours, to chain
    capture.sType = VK_STRUCTURE_TYPE_BUFFER_OPAQUE_CAPTURE_ADDRESS_CREATE_INFO;
    BufferDesc wanted;
    wanted.size = 256u;
    wanted.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    wanted.extensionStructs = {&capture};
    VkBufferCreateInfo one = MakeBufferCreateInfo(wanted); // size 256, usage STORAGE_BUFFER, pNext &capture,
                                                           // EXCLUSIVE, queueFamilyIndexCount 0, pQueueFamilyIndices null
    CHECK(one.sType == VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO && one.size == 256u && one.usage == VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    CHECK(one.pNext == &capture && one.flags == 0u);
    CHECK(one.sharingMode == VK_SHARING_MODE_EXCLUSIVE && one.queueFamilyIndexCount == 0u && one.pQueueFamilyIndices == nullptr);
    wanted.queueFamilies = {3u};
    VkBufferCreateInfo alone = MakeBufferCreateInfo(wanted); // one family is no sharing: EXCLUSIVE, count 0, null
    CHECK(alone.sharingMode == VK_SHARING_MODE_EXCLUSIVE && alone.queueFamilyIndexCount == 0u && alone.pQueueFamilyIndices == nullptr);
    WRONG("concurrent_one", alone.sharingMode == VK_SHARING_MODE_CONCURRENT && alone.queueFamilyIndexCount == 1u);
    wanted.queueFamilies = {0u, 3u};
    VkBufferCreateInfo two = MakeBufferCreateInfo(wanted);  // CONCURRENT, count 2,
                                                            // pQueueFamilyIndices == wanted.queueFamilies.data()
    CHECK(two.sharingMode == VK_SHARING_MODE_CONCURRENT && two.queueFamilyIndexCount == 2u && two.pQueueFamilyIndices == wanted.queueFamilies.data());
}

// Step 10, By hand: the flags add up too
TRACE(byhand_step10_flags)
{
    const auto b = BufferBuilder().AddFlags(VK_BUFFER_CREATE_PROTECTED_BIT).AddFlags(VK_BUFFER_CREATE_DEVICE_ADDRESS_CAPTURE_REPLAY_BIT);
    CHECK(b.Desc().flags == (VK_BUFFER_CREATE_PROTECTED_BIT | VK_BUFFER_CREATE_DEVICE_ADDRESS_CAPTURE_REPLAY_BIT));
    CHECK(BufferDesc{}.memory == MemoryUsage::DeviceLocal);
}

// =====================================================================================================================
// Step 11: naming
TRACE(step11_names)
{
    KIT();                                                                   //~
    Buffer buffer = MakeBuffer(64u);                                         //~
    uint64_t number = reinterpret_cast<uint64_t>(buffer.Handle());   // the buffer's handle, as a number
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, number, "vertices");   // reports about it: "vertices"
    CHECK(Has(NamesInReport(buffer.Handle()), "vertices"));
    uint64_t errors = ValidationErrorsOnThisThread();                        //~
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, number, "");           // nothing happens: still "vertices"
    CHECK(Has(NamesInReport(buffer.Handle()), "vertices"));
    WRONG("name_empty_kept", !Has(NamesInReport(buffer.Handle()), "vertices"));
    errors = ValidationErrorsOnThisThread();                                 //~
    if (IsVariant("name_null_handle")) { const ChildResult app = NullNameInChild(false), tests = NullNameInChild(true); WRONG("name_null_handle", app.reported && app.crashed && tests.reported && !tests.crashed); return; }   //~
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, 0u, "nothing");        // nothing happens: no report
    CHECK(ValidationErrorsOnThisThread() == errors);
}

// =====================================================================================================================
// Step 12: fences
TRACE(step12_fences)
{
    KIT();                                                                   //~
    Captured log;                                                            //~
    Fence fence = Fence::Create(device).Value();           // made unsignalled: nothing will signal it
    bool now = fence.IsSignalled();                        // false
    CHECK(!now);
    Result<void> waited = fence.Wait(0u);                  // Timeout, at once; nothing logged
    CHECK(!waited && waited.GetError().Code() == ErrorCode::Timeout && log.sink->Records().empty());
    WRONG("timeout_is_failure", !waited && waited.GetError().Code() == ErrorCode::VulkanCallFailed && log.Count(LogLevel::Error) == 1u);
    Fence ready = FenceBuilder().SetSignalled(true).Build(device).Value();   // signalled from the start
    bool at = ready.IsSignalled();                         // true
    CHECK(at);
    WRONG("signalled_ignored", !at);
    Result<void> w = ready.Wait(1'000'000'000ull);         // success, at once
    CHECK(w);
    WRONG("signalled_ignored", !w && w.GetError().Code() == ErrorCode::Timeout);
    Result<void> reset = ready.Reset();                    // success
    bool after = ready.IsSignalled();                      // false: lowered again
    CHECK(reset && !after);
}

// Step 12, By hand: the builder keeps what it is given
TRACE(byhand_step12_builder)
{
    VkExportFenceCreateInfo exportInfo{};
    exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_FENCE_CREATE_INFO;
    const auto b = FenceBuilder().SetDebugName("frame fence").AddExtensionStruct(&exportInfo);
    CHECK(b.Desc().debugName == "frame fence" && b.Desc().extensionStructs.size() == 1u && b.Desc().extensionStructs[0] == &exportInfo);
    // UINT64_MAX nanoseconds, in years of 365.25 days
    CHECK(static_cast<uint64_t>(static_cast<double>(UINT64_MAX) / 1e9 / 86400.0 / 365.25) == 584u);
}

// =====================================================================================================================
// Step 13: a command pool
TRACE(step13_pool)
{
    KIT();                                                                   //~
    CommandPoolDesc desc;
    desc.queueFamily = device.GraphicsQueue().FamilyIndex();         // 0 on this machine
    CHECK(desc.queueFamily == 0u);
    CommandPool commands = CommandPool::Create(device, desc).Value();   // commands.Handle(): a pool, not null
    CHECK(commands.Handle() != VK_NULL_HANDLE);
    VkCommandBuffer one = commands.AllocatePrimary().Value();             // one primary
    std::vector<VkCommandBuffer> three = commands.AllocatePrimary(3u).Value();   // three more primaries
    std::vector<VkCommandBuffer> two = commands.AllocateSecondary(2u).Value();   // two secondaries
                                                                        // six handles, none null, no two the same
    std::vector<VkCommandBuffer> all = three;                                //~
    all.insert(all.end(), two.begin(), two.end()); all.push_back(one);       //~
    std::sort(all.begin(), all.end());                                       //~
    CHECK(all.size() == 6u && std::adjacent_find(all.begin(), all.end()) == all.end() && all.front() != VK_NULL_HANDLE);
    Result<void> reset = commands.Reset();     // success
    CHECK(reset);
}

// Step 13, By hand: a secondary run from a primary (what the test does), with the layer watching
TRACE(byhand_step13_secondary)
{
    if (IsVariant("submit_drops_fence")) return;
    KIT();
    Buffer buffer = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    VkCommandBuffer secondary = pool.AllocateSecondary(1u).Value().front();
    VkCommandBufferInheritanceInfo inheritance{};
    inheritance.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.pInheritanceInfo = &inheritance;
    vkBeginCommandBuffer(secondary, &begin);
    vkCmdFillBuffer(secondary, buffer.Handle(), 0u, VK_WHOLE_SIZE, 0x2ECDu);
    vkEndCommandBuffer(secondary);
    const uint64_t errors = ValidationErrorsOnThisThread();
    g_lastText.clear();
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) { vkCmdExecuteCommands(cb, 1u, &secondary); });
    CHECK(ran && ValidationErrorsOnThisThread() == errors && ReadBack(buffer, 16u)[15] == 0x2ECDu);
    WRONG("secondary_is_primary", ValidationErrorsOnThisThread() > errors &&
                                  g_lastText.find("VUID-vkCmdExecuteCommands-pCommandBuffers-00088") != std::string::npos);
}

// =====================================================================================================================
// Step 14: made, and moved
TRACE(step14_create_move)
{
    KIT();                                                                   //~
    Captured log;                                                            //~
    Log::SetLevel(LogLevel::Debug);                                          //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();            //~
    BufferDesc vertices;
    vertices.size = 1000u;
    vertices.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    vertices.memory = MemoryUsage::HostVisible;
    vertices.debugName = "vertices";
    Result<Buffer> made = Buffer::Create(device, allocator, vertices);
        // a VkBuffer, with 1000 bytes of the allocator's memory bound to it   live allocations 1
        // the log, at Debug: Buffer 'vertices': 1000 bytes, host visible, mapped
    CHECK(made && made->Handle() != VK_NULL_HANDLE && allocator.Stats().liveAllocations == 1u);
    CHECK(log.Has(LogLevel::Debug, "Buffer", "Buffer 'vertices': 1000 bytes, host visible, mapped"));
    {
        Buffer first = std::move(made).Value();      // first owns the buffer and its range
        Buffer second = std::move(first);            // second owns them. first: no handle, no allocator
        CHECK(second.Size() == 1000u && first.Handle() == VK_NULL_HANDLE && first.Size() == 0u);
    }                                  // second gives both back; first gives nothing   live allocations 0, bytes used 0
    CHECK(allocator.Stats().liveAllocations == 0u && allocator.Stats().usedBytes == 0u);
    WRONG("move_keeps_source", allocator.Stats().usedBytes > (uint64_t(1) << 63) && ValidationErrorsOnThisThread() == errorsBefore);
    if (IsVariant("move_keeps_source")) std::printf("  move_keeps_source: usedBytes %llu\n", (unsigned long long)allocator.Stats().usedBytes);   //~
}

// Step 14: assignment
TRACE(step14_assign)
{
    KIT();                                                                   //~
    Buffer target = MakeBuffer(512u);        // live allocations 1
    Buffer source = MakeBuffer(256u);        // live allocations 2
    VkBuffer was = source.Handle();                                          //~
    VkBuffer old = target.Handle();                                          //~
    target = std::move(source);              // target's old buffer and its 512 bytes given back now   live 1
                                             // target: source's buffer, Size() 256.  source: nothing
    CHECK(allocator.Stats().liveAllocations == 1u && target.Handle() == was && target.Size() == 256u && source.Handle() == VK_NULL_HANDLE);
    CHECK(Destroyed(old));
    WRONG("assign_keeps_old", allocator.Stats().liveAllocations == 2u && Destroyed(old));
    Buffer& alias = target;                  // a second name for target
    target = std::move(alias);               // nothing changes: Size() 256, live allocations 1
    CHECK(target.Handle() == was && target.Size() == 256u && allocator.Stats().liveAllocations == 1u);
    WRONG("assign_no_self_check", target.Handle() == VK_NULL_HANDLE && target.Size() == 0u && allocator.Stats().liveAllocations == 0u);
}

// =====================================================================================================================
// Step 15: the accessors, and Write
TRACE(step15_write)
{
    KIT();                                                                   //~
    Buffer buffer = MakeBuffer(1000u);       // Size() 1000, Usage() TRANSFER_SRC, IsHostVisible() true
    CHECK(buffer.Size() == 1000u && buffer.Usage() == VK_BUFFER_USAGE_TRANSFER_SRC_BIT && buffer.IsHostVisible() && buffer.MappedData() != nullptr);
    std::vector<std::byte> bytes(8, std::byte{0x7F});            // 8 bytes, each 0x7F
    Result<void> a = buffer.Write(bytes, 992u);                  // success: bytes 992 to 999 are 0x7F
    CHECK(a && std::memcmp(static_cast<const std::byte*>(buffer.MappedData()) + 992, bytes.data(), 8) == 0);
    Result<void> b = buffer.Write(bytes, 993u);                  // InvalidArgument: it would end at 1001
    CHECK(!b && b.GetError().Code() == ErrorCode::InvalidArgument);
    Result<void> c = buffer.Write(bytes, UINT64_MAX - 4u);       // InvalidArgument: the offset is past the end
    CHECK(!c && c.GetError().Code() == ErrorCode::InvalidArgument);
}

// Step 15: a buffer with no mapping
TRACE(step15_moved_from)
{
    KIT();                                                                   //~
    Buffer local = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::DeviceLocal);
                                             // IsHostVisible() true: on this machine every memory is mapped
    CHECK(local.IsHostVisible());
    Buffer taken = std::move(local);         // local: no mapping now. MappedData() null, IsHostVisible() false
    CHECK(local.MappedData() == nullptr && !local.IsHostVisible());
    WRONG("host_visible_always", local.IsHostVisible());
    Result<void> nothing = local.Write({});  // success: nothing to write needs no mapping
    CHECK(nothing);
    WRONG("write_mapping_first", !nothing && nothing.GetError().Code() == ErrorCode::InvalidArgument);
    std::vector<std::byte> one(1);                                           //~
    Result<void> some = local.Write(one);    // InvalidArgument: past the end of a buffer whose Size() is now 0
    CHECK(!some && some.GetError().Code() == ErrorCode::InvalidArgument && local.Size() == 0u);
}

// Step 15, By hand: the sum that wraps
TRACE(byhand_step15_wrap)
{
    const uint64_t offset = UINT64_MAX - 4u;
    CHECK(offset + 8u == 3u);                                       // the end, as a sum, wraps round to 3
    CHECK(offset + 8u <= 1000u);                                    // so "end <= size" lets it through
    // and the destination, mapped + offset, is 5 bytes before the mapping: offset is -5 modulo 2^64
    CHECK(static_cast<uint64_t>(0u) - offset == 5u);
}

// =====================================================================================================================
// Step 16: a submission by hand
TRACE(step16_submit)
{
    KIT();                                                                   //~
    if (IsVariant("submit_drops_fence")) { std::printf("  (the submission by hand: its own check below)\n"); }   //~
    Buffer target = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);   //~
    VkCommandBuffer cb = pool.AllocatePrimary().Value();   //~
    VkCommandBufferBeginInfo begin{};   //~
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;   //~
    vkBeginCommandBuffer(cb, &begin);                                        // cb: recording   //~
    vkCmdFillBuffer(cb, target.Handle(), 0u, VK_WHOLE_SIZE, 0x5EED5EEDu);    // written down; nothing runs   //~
    RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   //~
    vkEndCommandBuffer(cb);                                                  // cb: ready to submit   //~
    VkCommandBufferSubmitInfo one{};   //~
    one.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;   //~
    one.commandBuffer = cb;   //~
    VkSubmitInfo2 submit{};   //~
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;   //~
    submit.commandBufferInfoCount = 1u;   //~
    submit.pCommandBufferInfos = &one;   //~
    Fence fence = Fence::Create(device).Value();
    Result<void> sent = device.GraphicsQueue().Submit(submit, fence.Handle());   // success: the GPU has it
    Result<void> done = fence.Wait(5'000'000'000ull);            // success: the GPU has run it
    uint32_t word = static_cast<const uint32_t*>(target.MappedData())[15];   // 0x5EED5EED
    CHECK(sent && done && word == 0x5EED5EEDu);
    WRONG("submit_drops_fence", sent && !done && done.GetError().Code() == ErrorCode::Timeout);
    if (!done) vkDeviceWaitIdle(device.Handle());                            //~
}

// Step 16: ImmediateSubmit
TRACE(step16_immediate)
{
    if (IsVariant("submit_drops_fence")) return;                             //~
    KIT();                                                                   //~
    Buffer target = MakeBuffer(64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdFillBuffer(cb, target.Handle(), 0u, VK_WHOLE_SIZE, 0xC0FFEE00u);    // written down; nothing runs
        CHECK(static_cast<const uint32_t*>(target.MappedData())[15] != 0xC0FFEE00u);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });                                                 // success, and the GPU has run the fill
    uint32_t word = static_cast<const uint32_t*>(target.MappedData())[15];   // 0xC0FFEE00
    CHECK(ran && word == 0xC0FFEE00u);
}

// =====================================================================================================================
// Step 17: StageUpload
TRACE(step17_stage)
{
    if (IsVariant("submit_drops_fence")) return;                             //~
    KIT();                                                                   //~
    Buffer destination = MakeBuffer(1024u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                    MemoryUsage::DeviceLocal);
    std::vector<uint32_t> values(256, 0xA5A5A5A5u);              // 256 words: 1024 bytes
    std::optional<Buffer> staging;                               // empty: somewhere to keep one
    uint64_t errors = ValidationErrorsOnThisThread();                        //~
    g_lastText.clear();                                                      //~
    Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        Result<Buffer> s = StageUpload(device, allocator, cb, destination, std::as_bytes(std::span(values)));
                // s: a 1024-byte host-visible buffer named "staging", holding values,
                // and in cb, a copy from it into destination: recorded, not run
        CHECK(s && s->Size() == 1024u && s->Usage() == VK_BUFFER_USAGE_TRANSFER_SRC_BIT && s->IsHostVisible());
        CHECK(s && std::memcmp(s->MappedData(), values.data(), 1024u) == 0);
        CHECK(destination.MappedData() && std::memcmp(destination.MappedData(), values.data(), 1024u) != 0);   // not run yet
        CHECK(s && Has(NamesInReport(s->Handle()), "staging"));
        staging.emplace(std::move(s).Value());                   // kept: it outlives the callback
    });                                                // the copy has run: destination holds values
    CHECK(ran && ReadBack(destination, 256u) == values);
    WRONG("staging_no_src", ValidationErrorsOnThisThread() > errors && g_lastText.find("VUID-vkCmdCopyBuffer-srcBuffer-00118") != std::string::npos);
    staging.reset();                                   // now the staging buffer may go
}

// Step 17's further cases: the two refusals make nothing and record nothing
TRACE(byhand_step17_refused)
{
    if (IsVariant("submit_drops_fence")) return;
    KIT();
    Buffer destination = MakeBuffer(1024u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::DeviceLocal);
    Buffer noWayIn = MakeBuffer(64u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal);
    std::vector<std::byte> tooMuch(2000u), little(16u);
    const uint64_t live = allocator.Stats().liveAllocations;
    VkCommandBuffer cb = pool.AllocatePrimary().Value();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    vkBeginCommandBuffer(cb, &begin);
    auto big = StageUpload(device, allocator, cb, destination, tooMuch);
    auto none = StageUpload(device, allocator, cb, noWayIn, little);
    CHECK(!big && big.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(allocator.Stats().liveAllocations == live);
    vkEndCommandBuffer(cb);
    vkFreeCommandBuffers(device.Handle(), pool.Handle(), 1u, &cb);
    // By hand: the staging buffer let go inside the callback, before the copy has run
    const uint64_t errors = ValidationErrorsOnThisThread();
    g_lastText.clear();
    std::vector<std::byte> bytes(64u, std::byte{1});
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer c) {
        auto s = StageUpload(device, allocator, c, destination, bytes);
        CHECK(s);
    });
    std::printf("  step 17 dropped staging: errors +%llu, last: %s\n", (unsigned long long)(ValidationErrorsOnThisThread() - errors), g_lastText.c_str());
    CHECK(!ran && ran.GetError().Code() == ErrorCode::ValidationFailed && ValidationErrorsOnThisThread() == errors + 1u);
    CHECK(g_lastText.find("vkEndCommandBuffer()") != std::string::npos && g_lastText.find("[staging] was destroyed") != std::string::npos);
    CHECK(g_lastText.find("VUID-vkEndCommandBuffer-commandBuffer-00059") != std::string::npos);
    // the same under the tests' messenger: the layer stops vkEndCommandBuffer, which returns VALIDATION_FAILED
    g_stopReported = true;
    auto stopped = ImmediateSubmit(device, pool, [&](VkCommandBuffer c) {
        auto s = StageUpload(device, allocator, c, destination, bytes);
        CHECK(s);
    });
    g_stopReported = false;
    std::printf("  step 17 dropped staging, the tests' messenger: %s\n", stopped ? "success" : stopped.GetError().Detail().c_str());
    CHECK(!stopped && stopped.GetError().Code() == ErrorCode::VulkanCallFailed);
}

// =====================================================================================================================
// Step 18: a device address
TRACE(step18_address)
{
    KIT(true);                                                               //~
    Buffer addressed = MakeBuffer(256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                  MemoryUsage::DeviceLocal);
    Result<VkDeviceAddress> a = addressed.DeviceAddress();     // a number, not 0
    CHECK(a && *a != 0u && g_addressCalls > 0);
    Buffer plain = MakeBuffer(256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal);
    int calls = g_addressCalls;                                              //~
    uint64_t errors = ValidationErrorsOnThisThread();                        //~
    g_lastText.clear();                                                      //~
    Result<VkDeviceAddress> b = plain.DeviceAddress();         // InvalidArgument, and Vulkan was not asked
    CHECK(!b && b.GetError().Code() == ErrorCode::InvalidArgument && g_addressCalls == calls);
    WRONG("address_asked_anyway", b && *b != 0u && ValidationErrorsOnThisThread() > errors && g_lastText.find("VUID-VkBufferDeviceAddressInfo-buffer-02601") != std::string::npos);
    if (IsVariant("address_asked_anyway")) { g_stopReported = true; const Result<VkDeviceAddress> inTests = plain.DeviceAddress(); g_stopReported = false; WRONG("address_asked_anyway", !inTests && inTests.GetError().Code() == ErrorCode::FeatureUnsupported); }   //~
    if (IsVariant("address_asked_anyway")) std::printf("  address_asked_anyway: has %d, errors +%llu, %.300s\n", int(bool(b)), (unsigned long long)(ValidationErrorsOnThisThread() - errors), g_lastText.c_str());   //~
}

// =====================================================================================================================
// Step 19: HostBuffer
TRACE(step19_host_buffer)
{
    KIT();                                                                   //~
    Captured log;                                                            //~
    std::vector<float> corners{-1.f, -1.f, 0.f, 1.f, -1.f, 0.f};    // 6 floats: 24 bytes
    Result<Buffer> made = HostBuffer(device, allocator, corners, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "corners");
        // a 24-byte host-visible buffer, made for VERTEX_BUFFER, named "corners", holding the 24 bytes
    CHECK(made && made->Size() == 24u && made->IsHostVisible() && made->Usage() == VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    CHECK(made && std::memcmp(made->MappedData(), corners.data(), 24u) == 0);
    Result<Buffer> none = HostBuffer(device, allocator, std::span<const std::byte>{}, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        // InvalidArgument, "HostBuffer of no data", and one Error line in the log, under Buffer
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument && none.GetError().Detail() == "HostBuffer of no data");
    CHECK(log.Count(LogLevel::Error) == 1u && log.sink->Records().size() == 1u && log.sink->Records()[0].category == "Buffer");
    CHECK(made && Has(NamesInReport(made->Handle()), "corners"));
}

// Step 19, By hand: an array of three 16-bit indices
TRACE(byhand_step19_indices)
{
    KIT();
    std::array<uint16_t, 3> indices{0u, 1u, 2u};
    auto whole = HostBuffer(device, allocator, indices, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
    CHECK(whole && whole->Size() == 6u && std::memcmp(whole->MappedData(), indices.data(), 6u) == 0);
}
