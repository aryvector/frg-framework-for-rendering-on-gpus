// Lesson 79's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 79 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/GpuMemory/ExternalMemory.cpp), which is linked first, so the answer's
// definitions are what runs.
// Step 8's traces only compare fields: no GPU. Steps 7, 9, 10 and 11 run on an AMD Radeon RX 9070 XT (AMD's
// driver 26.10.1), the only Vulkan device in this run, with validation layer 1.4.357, through the
// engine's own Instance and Device: the course's lavapipe has no external memory. One more messenger keeps each error
// the layer reports and answers VK_TRUE, as the tests' StopReportedCalls (GpuDevice.hpp) does: a reported call stops.
// No trace here sees a report: each checks that none came.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>   // CloseHandle, HANDLE

#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/ExternalMemory.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;

// ---- the layer's reports: each error, kept
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(std::string(data->pMessageIdName ? data->pMessageIdName : "") + " | " +
                        (data->pMessage ? data->pMessage : ""));
    std::printf("  report: %.900s\n", g_reports.back().c_str());
    return VK_TRUE;   // the tests' messenger: a reported call is stopped
}

struct Kit
{
    Instance instance;   // first: destroyed last
    Device   device;
    VkDebugUtilsMessengerEXT keep{VK_NULL_HANDLE};
    ~Kit()
    {
        (void)device.WaitIdle();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
// A device on an instance of its own, with VK_KHR_external_memory_win32 when nt is set.
static std::unique_ptr<Kit> MakeKit(bool nt)
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 79 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (nt) builder.AddRequiredExtension("VK_KHR_external_memory_win32");
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value()});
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

// A 1024-byte storage buffer made for OPAQUE_WIN32 (VkExternalMemoryBufferCreateInfo), as the tests make theirs.
static VkBuffer SharedBuffer(const Device& device)
{
    VkExternalMemoryBufferCreateInfo x{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
    x.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.pNext = &x;
    bi.size = 1024u;
    bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer b = VK_NULL_HANDLE;
    vkCreateBuffer(device.Handle(), &bi, nullptr, &b);
    return b;
}

static bool All(const std::array<uint8_t, VK_UUID_SIZE>& a, uint8_t v)
{
    return std::all_of(a.begin(), a.end(), [v](uint8_t x) { return x == v; });
}
static bool Fails(const Result<ExportedMemory>& r, ErrorCode code, const char* detail)
{
    return !r.HasValue() && r.GetError().Code() == code && r.GetError().Detail() == detail;
}

// =====================================================================================================================
// Step 7: what this GPU says it shares
TRACE(step7)
{
    auto kit = MakeKit(false);                                     //~
    [[maybe_unused]] const Device& device = kit->device;           //~
    VkPhysicalDevice gpu = device.PhysicalHandle();                // the RX 9070 XT
    ExternalSupport nt = QueryExternalBufferSupport(gpu, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                                    VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
        // nt: exportable true, importable true, dedicatedOnly false
    CHECK(nt.exportable && nt.importable && !nt.dedicatedOnly);
    WRONG("export_bit_as_import", nt.exportable && nt.importable);
    ExternalSupport fd = QueryExternalBufferSupport(gpu, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                                    VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);
        // fd: all three false
    CHECK(!fd.exportable && !fd.importable && !fd.dedicatedOnly);
    ExternalSupport sem = QueryExternalSemaphoreSupport(gpu, VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT);
        // sem: exportable true, importable true, dedicatedOnly false
    CHECK(sem.exportable && sem.importable && !sem.dedicatedOnly);
    DeviceIds ids = QueryDeviceIds(gpu);
        // ids.device: byte 4 is 3, the other 15 are 0; ids.driver: the 11 letters "AMD-WIN-DRV", then 5 zeros
    CHECK(ids.device[4] == 3u);
    CHECK(std::count(ids.device.begin(), ids.device.end(), uint8_t{0}) == 15);
    CHECK(std::memcmp(ids.driver.data(), "AMD-WIN-DRV", 11) == 0 && std::count(ids.driver.begin() + 11, ids.driver.end(), uint8_t{0}) == 5);
    CHECK(g_reports.empty());
}

// Step 7, By hand: the buffer asked about for D3D12_RESOURCE, and a version that never reads the dedicated bit.
TRACE(byhand_step7)
{
    auto kit = MakeKit(false);
    const VkPhysicalDevice gpu = kit->device.PhysicalHandle();
    const ExternalSupport d3d = QueryExternalBufferSupport(gpu, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                                           VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT);
    CHECK(!d3d.exportable && d3d.importable && d3d.dedicatedOnly);
    WRONG("dedicated_never", !d3d.exportable && d3d.importable && !d3d.dedicatedOnly);
    WRONG("export_bit_as_import", !d3d.exportable && !d3d.importable);   // the export bit, 0, read twice
    const ExternalSupport kmt = QueryExternalBufferSupport(gpu, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                                           VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT);
    CHECK(kmt.exportable && kmt.importable && !kmt.dedicatedOnly);
    const ExternalSupport syncFd = QueryExternalSemaphoreSupport(gpu, VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT);
    CHECK(!syncFd.exportable && !syncFd.importable);
    WRONG("semaphore_always_exportable", syncFd.exportable);
    CHECK(g_reports.empty());
}

// =====================================================================================================================
// Step 8: the rules of an import, on fields alone
TRACE(step8)
{
    ExportedMemory e;                                  // fd -1, win32Handle null, OPAQUE_FD, size 0, type 0
    CHECK(e.fd == -1 && e.win32Handle == nullptr && e.handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);
    e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    e.win32Handle = reinterpret_cast<void*>(0x40);     // a made-up handle: the check only asks whether there is one
    e.allocationSize = 1024;
    e.ids.device.fill(1);                              // the exporter's identifiers: all 1s, and all 2s
    e.ids.driver.fill(2);
    MemoryImport i;
    i.allocationSize = 1024;                           // the exporter's size and memory type (0, in both)
    i.ids = e.ids;                                     // the same device and driver
    i.bufferHandleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    std::vector<std::string> none = ValidateMemoryImport(e, i);   // none: empty
    CHECK(none.empty());
    i.allocationSize = 512;
    i.ids.driver[0] = 9;
    std::vector<std::string> two = ValidateMemoryImport(e, i);
    // two[0]: "the driverUUIDs differ: an opaque handle crosses only to the same driver build"
    // two[1]: "an allocation size of 512, not the exporter's 1024 (VUID-VkMemoryAllocateInfo-allocationSize-01743)"
    CHECK(two.size() == 2u);
    CHECK(two.size() == 2u && two[0] == "the driverUUIDs differ: an opaque handle crosses only to the same driver build");
    CHECK(two.size() == 2u &&
          two[1] == "an allocation size of 512, not the exporter's 1024 (VUID-VkMemoryAllocateInfo-allocationSize-01743)");
    WRONG("vuid_01742_for_windows", two.size() == 2u && two[1].find("01742") != std::string::npos);
    WRONG("opaque_rules_fd_only", two.empty());
}

// Step 8, the further cases' table: each row is the matching import of the trace with one change.
static ExportedMemory NtExport()
{
    ExportedMemory e;
    e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    e.win32Handle = reinterpret_cast<void*>(0x40);
    e.allocationSize = 1024u;
    e.ids.device.fill(1u);
    e.ids.driver.fill(2u);
    return e;
}
static MemoryImport Matching(const ExportedMemory& e)
{
    MemoryImport i;
    i.allocationSize = 1024u;
    i.ids = e.ids;
    i.bufferHandleTypes = e.handleType;
    return i;
}
static bool Only(const std::vector<std::string>& p, const std::string& text) { return p.size() == 1u && p[0] == text; }

TRACE(byhand_step8)
{
    ExportedMemory e = NtExport();
    e.win32Handle = nullptr;
    CHECK(Only(ValidateMemoryImport(e, Matching(e)), "no handle: none was exported, or it was closed"));
    WRONG("win32_handle_not_checked", ValidateMemoryImport(e, Matching(e)).empty());

    e = NtExport();
    e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;   // fd still -1
    CHECK(Only(ValidateMemoryImport(e, Matching(e)), "no file descriptor: none was exported, or an import has taken it"));

    e = NtExport();
    MemoryImport i = Matching(e);
    i.ids.device[15] = 9u;
    CHECK(Only(ValidateMemoryImport(e, i), "the deviceUUIDs differ: an opaque handle crosses only to the same device"));

    i = Matching(e);
    i.memoryTypeIndex = 2u;
    CHECK(Only(ValidateMemoryImport(e, i), "memory type 2, not the exporter's 0 (VUID-VkMemoryAllocateInfo-allocationSize-01743)"));

    i = Matching(e);
    i.allocationSize = 2048u;
    CHECK(Only(ValidateMemoryImport(e, i), "an allocation size of 2048, not the exporter's 1024 (VUID-VkMemoryAllocateInfo-allocationSize-01743)"));
    WRONG("size_larger_allowed", ValidateMemoryImport(e, i).empty());

    ExportedMemory fd = NtExport();
    fd.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    fd.win32Handle = nullptr;
    fd.fd = 7;
    i = Matching(fd);
    i.allocationSize = 512u;
    CHECK(Only(ValidateMemoryImport(fd, i), "an allocation size of 512, not the exporter's 1024 (VUID-VkMemoryAllocateInfo-allocationSize-01742)"));

    i = Matching(e);
    i.bufferHandleTypes = 0u;
    CHECK(Only(ValidateMemoryImport(e, i), "the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)"));

    ExportedMemory kmt = NtExport();
    kmt.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;
    i = Matching(kmt);
    i.ids.driver[0] = 9u;
    CHECK(Only(ValidateMemoryImport(kmt, i), "the driverUUIDs differ: an opaque handle crosses only to the same driver build"));
    WRONG("kmt_left_out", Only(ValidateMemoryImport(kmt, i), "no file descriptor: none was exported, or an import has taken it"));

    ExportedMemory dma = NtExport();
    dma.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT;
    dma.win32Handle = nullptr;
    dma.fd = 7;
    MemoryImport anything;
    anything.allocationSize = 4096u;
    anything.bufferHandleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT;
    CHECK(All(anything.ids.device, 0u) && ValidateMemoryImport(dma, anything).empty());

    // all six questions at once: the order of the list
    ExportedMemory gone = NtExport();
    gone.win32Handle = nullptr;
    MemoryImport worst;   // all zero: other identifiers, size 0, no buffer handle types
    worst.memoryTypeIndex = 1u;
    const std::vector<std::string> all = ValidateMemoryImport(gone, worst);
    CHECK(all.size() == 6u && all[0].rfind("no handle", 0) == 0 && all[1].find("deviceUUID") != std::string::npos &&
          all[2].find("driverUUID") != std::string::npos && all[3].rfind("an allocation size of 0", 0) == 0 &&
          all[4].rfind("memory type 1", 0) == 0 && all[5].find("02985") != std::string::npos);
    WRONG("driver_before_device", all.size() == 6u && all[1].find("driverUUID") != std::string::npos);
}

// =====================================================================================================================
// Step 9: exportable memory on this GPU, and the file descriptor export it cannot make
TRACE(step9)
{
    auto kit = MakeKit(true);                                      //~
    [[maybe_unused]] const Device& device = kit->device;           //~
    const VkBuffer from = SharedBuffer(device);                    //~
    Result<ExportableMemory> m = AllocateExportable(device, from, 0, false, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
        // m: memory, allocationSize 1024, memoryTypeIndex 0: the only type the buffer allows
    CHECK(m.HasValue() && m->memory != VK_NULL_HANDLE && m->allocationSize == 1024u && m->memoryTypeIndex == 0u);
    Result<ExportableMemory> mapped = AllocateExportable(device, from, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, false,
                                                         VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
        // mapped: FeatureUnsupported, "no memory type the buffer allows has the properties asked for"
    CHECK(!mapped.HasValue() && mapped.GetError().Code() == ErrorCode::FeatureUnsupported &&
          mapped.GetError().Detail() == "no memory type the buffer allows has the properties asked for");
    Result<ExportedMemory> e = ExportMemoryFd(device, *m);
        // e: FeatureUnsupported, "the device was made without VK_KHR_external_memory_fd"
    CHECK(Fails(e, ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_fd"));
    CHECK(g_reports.empty());
    if (m.HasValue()) vkFreeMemory(device.Handle(), m->memory, nullptr);   //~
    vkDestroyBuffer(device.Handle(), from, nullptr);                       //~
}

// Step 9, By hand: properties the type lacks, asked for with DEVICE_LOCAL; the memory types; no export info.
TRACE(byhand_step9)
{
    auto kit = MakeKit(true);
    const Device& device = kit->device;
    const VkBuffer from = SharedBuffer(device);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(device.Handle(), from, &r);
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(device.PhysicalHandle(), &mp);
    CHECK(r.memoryTypeBits == 0x1u && r.size == 1024u);
    CHECK(mp.memoryTypeCount == 16u && mp.memoryTypes[0].propertyFlags == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    const Result<ExportableMemory> both = AllocateExportable(
        device, from, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_PROTECTED_BIT, false,
        VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    CHECK(!both.HasValue() && both.GetError().Code() == ErrorCode::FeatureUnsupported);
    WRONG("properties_any_of", both.HasValue() && both->memoryTypeIndex == 0u);
    if (both.HasValue()) vkFreeMemory(device.Handle(), both->memory, nullptr);
    CHECK(g_reports.empty());
    vkDestroyBuffer(device.Handle(), from, nullptr);
}

// =====================================================================================================================
// Step 10: the file descriptor import, as far as it runs here: a refusal, before Vulkan sees the descriptor
TRACE(step10)
{
    auto kit = MakeKit(true);                                      //~
    [[maybe_unused]] const Device& device = kit->device;           //~
    ExportedMemory e;                                  // handleType OPAQUE_FD, size 0, type 0
    e.fd = 7;                                          // a made-up descriptor: the check runs before Vulkan sees it
    e.ids = QueryDeviceIds(device.PhysicalHandle());   // this device's identifiers
    Result<VkDeviceMemory> got = ImportMemoryFd(device, e, 0);
    // got: InvalidArgument, "the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)"
    // e.fd: still 7, the caller's
    CHECK(!got.HasValue() && got.GetError().Code() == ErrorCode::InvalidArgument &&
          got.GetError().Detail() == "the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)");
    CHECK(e.fd == 7);
    WRONG("fd_taken_on_refusal", e.fd == -1);
    CHECK(g_reports.empty());
}

// Step 10, By hand: two problems at once, joined
TRACE(byhand_step10)
{
    auto kit = MakeKit(true);
    const Device& device = kit->device;
    ExportedMemory e;
    e.fd = 7;
    e.ids = QueryDeviceIds(device.PhysicalHandle());
    e.ids.driver[0] ^= 0xFFu;
    const Result<VkDeviceMemory> got = ImportMemoryFd(device, e, 0u);
    CHECK(!got.HasValue() && got.GetError().Detail() ==
          "the driverUUIDs differ: an opaque handle crosses only to the same driver build; "
          "the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)");
    WRONG("fd_first_problem_only", !got.HasValue() &&
          got.GetError().Detail() == "the driverUUIDs differ: an opaque handle crosses only to the same driver build");
    CHECK(e.fd == 7 && g_reports.empty());
}

// =====================================================================================================================
// Step 11: an NT handle from one device to another, in one process
TRACE(step11)
{
    auto ka = MakeKit(true);                                       //~
    auto kb = MakeKit(true);                                       //~
    [[maybe_unused]] const Device& a = ka->device;                 //~
    [[maybe_unused]] const Device& b = kb->device;                 //~
    const VkBuffer from = SharedBuffer(a);                         //~
    Result<ExportableMemory> m = AllocateExportable(a, from, 0, false, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    CHECK(m.HasValue());
    Result<ExportedMemory> e = ExportMemoryWin32(a, *m);
        // e: handleType OPAQUE_WIN32, win32Handle not null, fd -1, allocationSize 1024, memoryTypeIndex 0,
        //    ids those of a's GPU
    CHECK(e.HasValue() && e->handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT && e->win32Handle != nullptr &&
          e->fd == -1 && e->allocationSize == 1024u && e->memoryTypeIndex == 0u &&
          e->ids.device == QueryDeviceIds(a.PhysicalHandle()).device && e->ids.driver == QueryDeviceIds(a.PhysicalHandle()).driver);
    WRONG("nt_type_not_set", e.HasValue() && e->handleType == VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);
    void* const before = e.HasValue() ? e->win32Handle : nullptr;   //~
    Result<VkDeviceMemory> got = ImportMemoryWin32(b, *e, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
        // got: b's own VkDeviceMemory for the same 1024 bytes; e->win32Handle unchanged
    CHECK(got.HasValue() && *got != VK_NULL_HANDLE && e->win32Handle == before);
    CloseHandle(static_cast<HANDLE>(e->win32Handle));
        // the handle closed: the import holds its own reference to the memory
    CHECK(g_reports.empty());
    if (got.HasValue()) vkFreeMemory(b.Handle(), *got, nullptr);           //~
    if (m.HasValue()) vkFreeMemory(a.Handle(), m->memory, nullptr);        //~
    vkDestroyBuffer(a.Handle(), from, nullptr);                            //~
}

// Step 11, further cases: a device without the extension; a refused import leaves the handle alone.
TRACE(byhand_step11)
{
    auto plain = MakeKit(false);
    const Result<ExportedMemory> none = ExportMemoryWin32(plain->device, ExportableMemory{});
    CHECK(Fails(none, ErrorCode::FeatureUnsupported, "the device was made without VK_KHR_external_memory_win32"));
    CHECK(vkGetDeviceProcAddr(plain->device.Handle(), "vkGetMemoryWin32HandleKHR") == nullptr);

    auto ka = MakeKit(true);
    const Device& a = ka->device;
    const VkBuffer from = SharedBuffer(a);
    const Result<ExportableMemory> m = AllocateExportable(a, from, 0u, false, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    Result<ExportedMemory> e = ExportMemoryWin32(a, *m);
    CHECK(e.HasValue());
    void* const handle = e->win32Handle;
    e->ids.driver[0] ^= 0xFFu;   // as if from another driver
    const Result<VkDeviceMemory> refused = ImportMemoryWin32(a, *e, 0u);
    CHECK(!refused.HasValue() && refused.GetError().Code() == ErrorCode::InvalidArgument &&
          refused.GetError().Detail() == "the driverUUIDs differ: an opaque handle crosses only to the same driver build; "
                                         "the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)");
    WRONG("nt_first_problem_only", !refused.HasValue() &&
          refused.GetError().Detail() == "the driverUUIDs differ: an opaque handle crosses only to the same driver build");
    WRONG("nt_check_skipped", refused.HasValue());
    CHECK(e->win32Handle == handle);
    DWORD flags = 0;
    CHECK(GetHandleInformation(static_cast<HANDLE>(handle), &flags) != 0);   // still open
    CloseHandle(static_cast<HANDLE>(handle));
    if (refused.HasValue()) vkFreeMemory(a.Handle(), *refused, nullptr);
    CHECK(g_reports.empty());
    vkFreeMemory(a.Handle(), m->memory, nullptr);
    vkDestroyBuffer(a.Handle(), from, nullptr);
}
