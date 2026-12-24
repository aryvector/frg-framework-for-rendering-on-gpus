/**
 * @file    Test79ExternalMemory.cpp
 * @brief   Lesson 79. What the device can share, the rules of an import, and memory exported by one device and
 *          imported by another.
 */
#include "GpuDevice.hpp"
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <GpuMemory/ExternalMemory.hpp>

#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>   // CloseHandle
#else
#include <unistd.h>    // close
#endif

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;

TEST_SUITE("L79")
{

namespace
{
const VkExternalMemoryHandleTypeFlagBits kFd = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

#ifdef _WIN32
// What the GPU tests below share memory through: an NT handle, so they check ExportMemoryWin32 and ImportMemoryWin32.
const VkExternalMemoryHandleTypeFlagBits kNative = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
const char* const kNativeExtension = "VK_KHR_external_memory_win32";
#else
// What the GPU tests below share memory through: a file descriptor, so they check ExportMemoryFd and ImportMemoryFd.
const VkExternalMemoryHandleTypeFlagBits kNative = kFd;
const char* const kNativeExtension = "VK_KHR_external_memory_fd";
#endif

// What the shared buffers are for: a storage buffer, which the GPU also writes and copies (the test across two devices
// moves its bytes with the GPU: a buffer made for export need not allow memory the CPU can map).
const VkBufferUsageFlags kSharedUsage =
    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

/// An export of 1024 bytes of memory type 2 from a device whose identifiers are all 1s and 2s, and the import that
/// matches it in every way.
ExportedMemory Exported()
{
    ExportedMemory e;
    e.fd = 7;
    e.allocationSize = 1024u;
    e.memoryTypeIndex = 2u;
    e.ids.device.fill(1u);
    e.ids.driver.fill(2u);
    return e;
}

MemoryImport Matching()
{
    MemoryImport i;
    i.allocationSize = 1024u;
    i.memoryTypeIndex = 2u;
    i.ids.device.fill(1u);
    i.ids.driver.fill(2u);
    i.bufferHandleTypes = kFd;
    return i;
}

bool Mentions(const std::vector<std::string>& problems, size_t k, const char* text)
{
    return k < problems.size() && problems[k].find(text) != std::string::npos;
}

/// Whether the GPU the tests choose has kNativeExtension and can export and import a storage buffer's memory through
/// a kNative handle.
bool CanShare()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    const VkPhysicalDevice p = gpu.device.PhysicalHandle();
    uint32_t n = 0u;
    vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> ext(n);
    vkEnumerateDeviceExtensionProperties(p, nullptr, &n, ext.data());
    bool has = false;
    for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, kNativeExtension) == 0;
    const ExternalSupport s = QueryExternalBufferSupport(p, kSharedUsage, kNative);
    return has && s.exportable && s.importable;
}

/// Whether the GPU the tests choose shares a storage buffer's memory through a kNative handle only as a dedicated
/// allocation. The course's imports take no VkMemoryDedicatedAllocateInfo, so they cannot import such memory.
bool SharesDedicatedOnly()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    return QueryExternalBufferSupport(gpu.device.PhysicalHandle(), kSharedUsage, kNative).dedicatedOnly;
}

FRG::Test::Gpu MakeSharingGpu()
{
    return FRG::Test::MakeGpu([](DeviceBuilder& b) { b.AddRequiredExtension(kNativeExtension); });
}

/// A 1024-byte storage buffer made for kNative handles.
VkBuffer MakeSharedBuffer(const Device& device)
{
    VkExternalMemoryBufferCreateInfo x{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
    x.handleTypes = kNative;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.pNext = &x;
    bi.size = 1024u;
    bi.usage = kSharedUsage;
    VkBuffer b = VK_NULL_HANDLE;
    REQUIRE(vkCreateBuffer(device.Handle(), &bi, nullptr, &b) == VK_SUCCESS);
    return b;
}

/// A device with the extension, and an allocator and a command pool for the GPU's copies.
std::unique_ptr<FRG::Test::Kit> MakeSharingKit()
{
    return FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddRequiredExtension(kNativeExtension); });
}

/// A barrier on the whole of @p buffer that also hands it from queue family @p from to @p to: from a device's queue to
/// VK_QUEUE_FAMILY_EXTERNAL after it wrote the shared memory, and back before it uses it again. A buffer made with
/// VK_SHARING_MODE_EXCLUSIVE keeps what another device wrote only through such a pair (the specification's queue family
/// ownership transfer).
void Hand(VkCommandBuffer cb, VkBuffer buffer, uint32_t from, uint32_t to, VkPipelineStageFlags2 srcStage,
          VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
{
    VkBufferMemoryBarrier2 b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    b.srcQueueFamilyIndex = from;
    b.dstQueueFamilyIndex = to;
    b.buffer = buffer;
    b.size = VK_WHOLE_SIZE;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.bufferMemoryBarrierCount = 1u;
    d.pBufferMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}

/// The 256 words of the shared @p buffer, as @p kit's GPU sees them: taken from VK_QUEUE_FAMILY_EXTERNAL, copied into
/// a host-visible buffer, made visible to the CPU. @p then, if set, is recorded after the copy (a write of the GPU's
/// own), and the buffer handed back to VK_QUEUE_FAMILY_EXTERNAL.
std::vector<uint32_t> Through(FRG::Test::Kit& kit, VkBuffer buffer, const std::function<void(VkCommandBuffer)>& then = {})
{
    const uint32_t family = kit.gpu.device.GraphicsQueue().FamilyIndex();
    const VkPipelineStageFlags2 transfer = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
    FRG::Resources::Buffer seen = FRG::Test::MakeBuffer(kit, 1024u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
        Hand(cb, buffer, VK_QUEUE_FAMILY_EXTERNAL, family, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, transfer,
             VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const VkBufferCopy all{0u, 0u, 1024u};
        vkCmdCopyBuffer(cb, buffer, seen.Handle(), 1u, &all);
        if (then)
        {
            // The write comes after the copy has read the word: a write-after-read needs only the order.
            Hand(cb, buffer, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, transfer, VK_ACCESS_2_NONE, transfer,
                 VK_ACCESS_2_TRANSFER_WRITE_BIT);
            then(cb);
            Hand(cb, buffer, family, VK_QUEUE_FAMILY_EXTERNAL, transfer, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                 VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE);
        }
        VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        host.srcStageMask = transfer;
        host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.memoryBarrierCount = 1u;
        d.pMemoryBarriers = &host;
        vkCmdPipelineBarrier2(cb, &d);
    });
    return FRG::Test::Words(seen, 256u);
}

/// The export and import the GPU tests use: the Win32 pair on Windows, the file descriptor's elsewhere.
Result<ExportedMemory> Export(const Device& device, const ExportableMemory& memory)
{
#ifdef _WIN32
    return ExportMemoryWin32(device, memory);
#else
    return ExportMemoryFd(device, memory);
#endif
}

Result<VkDeviceMemory> Import(const Device& device, ExportedMemory& exported, VkExternalMemoryHandleTypeFlags types)
{
#ifdef _WIN32
    return ImportMemoryWin32(device, exported, types);
#else
    return ImportMemoryFd(device, exported, types);
#endif
}

/// The caller's handle, closed with CloseHandle, or its descriptor with close, if an import has not taken it.
void Release(ExportedMemory& exported)
{
#ifdef _WIN32
    if (exported.win32Handle != nullptr) CloseHandle(static_cast<HANDLE>(exported.win32Handle));
    exported.win32Handle = nullptr;
#else
    if (exported.fd >= 0) close(exported.fd);
    exported.fd = -1;
#endif
}

/// What ExportMemoryFd answers on @p device: 0, FeatureUnsupported; 1, anything else. A call of the null that
/// vkGetDeviceProcAddr gives for vkGetMemoryFdKHR never returns: the test framework reports the access violation as
/// this test's crash, and the run ends there.
int ExportOutcome(const Device& device, const ExportableMemory& memory)
{
    const Result<ExportedMemory> e = ExportMemoryFd(device, memory);
    return !e && e.GetError().Code() == ErrorCode::FeatureUnsupported ? 0 : 1;
}
} // namespace

FRG_TEST("A buffer's sharing is what Vulkan reports for it",
         "A GPU answers per usage and per handle type; a program asks before it makes anything to share.",
         "vkGetPhysicalDeviceExternalBufferProperties; the three bits of externalMemoryFeatures.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        // Two usages: on a GPU whose answer depends on what the buffer is for, a question without the usage differs.
        for (const VkBufferUsageFlags usage : {VkBufferUsageFlags(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT),
                                              VkBufferUsageFlags(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT)})
            for (const VkExternalMemoryHandleTypeFlagBits type :
                 {kFd, VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT})
            {
                VkPhysicalDeviceExternalBufferInfo bi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO};
                bi.usage = usage;
                bi.handleType = type;
                VkExternalBufferProperties bp{VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES};
                vkGetPhysicalDeviceExternalBufferProperties(p, &bi, &bp);
                const VkExternalMemoryFeatureFlags f = bp.externalMemoryProperties.externalMemoryFeatures;
                const ExternalSupport s = QueryExternalBufferSupport(p, usage, type);
                CHECK(s.exportable == ((f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) != 0u));
                CHECK(s.importable == ((f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) != 0u));
                CHECK(s.dedicatedOnly == ((f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) != 0u));
            }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A semaphore's sharing is what Vulkan reports for it",
         "A GPU may share no semaphore at all: a program that waits on another's GPU work must learn that before it "
         "plans on it.",
         "vkGetPhysicalDeviceExternalSemaphoreProperties; its exportable and importable bits; dedicatedOnly false.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        for (const VkExternalSemaphoreHandleTypeFlagBits type :
             {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT, VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT})
        {
            VkPhysicalDeviceExternalSemaphoreInfo si{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO};
            si.handleType = type;
            VkExternalSemaphoreProperties sp{VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES};
            vkGetPhysicalDeviceExternalSemaphoreProperties(p, &si, &sp);
            const ExternalSupport s = QueryExternalSemaphoreSupport(p, type);
            CHECK(s.exportable == ((sp.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) != 0u));
            CHECK(s.importable == ((sp.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) != 0u));
            CHECK_FALSE(s.dedicatedOnly);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The identifiers are the device's deviceUUID and driverUUID",
         "An OPAQUE_FD handle crosses only between devices whose two identifiers \"Must match\": they travel with "
         "every export.",
         "VkPhysicalDeviceIDProperties in the pNext of vkGetPhysicalDeviceProperties2; both arrays copied.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
        vkGetPhysicalDeviceProperties2(gpu.device.PhysicalHandle(), &p2);
        const DeviceIds ids = QueryDeviceIds(gpu.device.PhysicalHandle());
        CHECK(std::memcmp(ids.device.data(), id.deviceUUID, VK_UUID_SIZE) == 0);
        CHECK(std::memcmp(ids.driver.data(), id.driverUUID, VK_UUID_SIZE) == 0);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An import that matches its export has no problem",
         "The same device and driver, the exporter's size and type, a buffer made for the handle type: every rule "
         "of an import met.",
         "Each rule checked; none broken, nothing reported.")
{
    CHECK(ValidateMemoryImport(Exported(), Matching()).empty());
}

FRG_TEST("A different device or driver is reported, for OPAQUE_FD",
         "The specification's compatibility table: for OPAQUE_FD, driverUUID and deviceUUID \"Must match\". The "
         "handle means nothing to another driver, and the layer cannot see two processes at once.",
         "Compare each array with the exporter's; a problem for each that differs.")
{
    MemoryImport other = Matching();
    other.ids.device[15] = 9u;
    const std::vector<std::string> p = ValidateMemoryImport(Exported(), other);
    REQUIRE(p.size() == 1u);
    CHECK(Mentions(p, 0u, "deviceUUID"));
    other.ids.driver[0] = 9u;
    const std::vector<std::string> q = ValidateMemoryImport(Exported(), other);
    REQUIRE(q.size() == 2u);
    CHECK(Mentions(q, 1u, "driverUUID"));
}

FRG_TEST("A size or a memory type other than the exporter's is reported",
         "VUID-VkMemoryAllocateInfo-allocationSize-01742: they \"must match those specified when the payload being "
         "imported was created\". Lesson 79's measurement imported half the size: vkAllocateMemory succeeded and the "
         "layer (1.4.357) said nothing until the bind.",
         "For OPAQUE_FD: allocationSize and memoryTypeIndex each against the exporter's, the VUID at the end.")
{
    MemoryImport half = Matching();
    half.allocationSize = 512u;
    half.memoryTypeIndex = 0u;
    const std::vector<std::string> p = ValidateMemoryImport(Exported(), half);
    REQUIRE(p.size() == 2u);
    CHECK(Mentions(p, 0u, "512, not the exporter's 1024"));
    CHECK(Mentions(p, 1u, "memory type 0, not the exporter's 2"));
    CHECK(Mentions(p, 1u, "01742"));
    MemoryImport twice = Matching();
    twice.allocationSize = 2048u;   // larger is as wrong as smaller
    CHECK(ValidateMemoryImport(Exported(), twice).size() == 1u);
}

FRG_TEST("A buffer not made for the handle type is reported",
         "Lesson 79's measurement, which lets a reported call go on, had the layer (1.4.357) report "
         "VUID-vkBindBufferMemory-memory-02985 for a buffer made without VkExternalMemoryBufferCreateInfo, and the "
         "import itself succeeding.",
         "The buffer's handle types must include the exported one.")
{
    MemoryImport plain = Matching();
    plain.bufferHandleTypes = 0u;
    const std::vector<std::string> p = ValidateMemoryImport(Exported(), plain);
    REQUIRE(p.size() == 1u);
    CHECK(Mentions(p, 0u, "02985"));
    plain.bufferHandleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT;
    CHECK(ValidateMemoryImport(Exported(), plain).size() == 1u);
}

FRG_TEST("No file descriptor is reported",
         "After a successful import the descriptor is Vulkan's: \"The application must not perform any operations on "
         "the file descriptor after a successful import.\"",
         "fd below 0: a problem.")
{
    ExportedMemory taken = Exported();
    taken.fd = -1;
    const std::vector<std::string> p = ValidateMemoryImport(taken, Matching());
    REQUIRE(p.size() == 1u);
    CHECK(Mentions(p, 0u, "no file descriptor"));
}

FRG_TEST("DMA_BUF is not held to the identifiers, the size or the type",
         "The compatibility table says \"No restriction\" for DMA_BUF, and VUID 01742 is about OPAQUE_FD: a dma-buf "
         "comes from other drivers too.",
         "The identifier, size and type checks only for OPAQUE_FD and the two OPAQUE_WIN32 types; the buffer's handle "
         "type for every type.")
{
    ExportedMemory dma = Exported();
    dma.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT;
    MemoryImport anything;
    anything.allocationSize = 4096u;
    anything.bufferHandleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT;
    CHECK(ValidateMemoryImport(dma, anything).empty());
    anything.bufferHandleTypes = kFd;
    CHECK(ValidateMemoryImport(dma, anything).size() == 1u);
}

FRG_TEST("An OPAQUE_WIN32 import is held to the same rules, and needs a handle, not a file descriptor",
         "Windows' opaque handles have rows of their own in the compatibility table, \"Must match\" like OPAQUE_FD's, and "
         "VUID 01743 holds them to the exporter's size and type as 01742 holds OPAQUE_FD. What they travel in is "
         "win32Handle; fd means nothing to them.",
         "For OPAQUE_WIN32 and OPAQUE_WIN32_KMT: a null win32Handle is the missing handle, and the identifiers, size "
         "and type are checked, with 01743.")
{
    ExportedMemory w = Exported();
    w.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    w.fd = -1;                                        // no file descriptor, and none needed
    w.win32Handle = reinterpret_cast<void*>(std::uintptr_t{0x40});    // never used: ValidateMemoryImport only asks whether there is one
    MemoryImport same = Matching();
    same.bufferHandleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    CHECK(ValidateMemoryImport(w, same).empty());
    MemoryImport other = same;
    other.ids.device[0] ^= 0xFFu;
    other.allocationSize = 2048u;
    const std::vector<std::string> p = ValidateMemoryImport(w, other);
    REQUIRE(p.size() == 2u);
    CHECK(Mentions(p, 0u, "deviceUUID"));
    CHECK(Mentions(p, 1u, "01743"));
    ExportedMemory closed = w;
    closed.win32Handle = nullptr;
    const std::vector<std::string> q = ValidateMemoryImport(closed, same);
    REQUIRE(q.size() == 1u);
    CHECK(Mentions(q, 0u, "no handle"));
    ExportedMemory kmt = w;
    kmt.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;
    other.bufferHandleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT;
    CHECK(ValidateMemoryImport(kmt, other).size() == 2u);
}

#ifdef _WIN32
FRG_TEST("On a device made without VK_KHR_external_memory_win32, an NT handle is not exported",
         "vkGetMemoryWin32HandleKHR is an extension's command: a device made without VK_KHR_external_memory_win32 "
         "gives null for it, and there is none to call.",
         "vkGetDeviceProcAddr for vkGetMemoryWin32HandleKHR, null being FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        REQUIRE(vkGetDeviceProcAddr(gpu.device.Handle(), "vkGetMemoryWin32HandleKHR") == nullptr);
        const ExportableMemory none{};
        const Result<ExportedMemory> e = ExportMemoryWin32(gpu.device, none);
        REQUIRE_FALSE(e);
        CHECK(e.GetError().Code() == ErrorCode::FeatureUnsupported);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

#endif
FRG_TEST("A device made without the extension cannot export",
         "vkGetMemoryFdKHR is an extension's command: on a device made without VK_KHR_external_memory_fd there is "
         "none to call.",
         "vkGetDeviceProcAddr for vkGetMemoryFdKHR; null is FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        REQUIRE(vkGetDeviceProcAddr(gpu.device.Handle(), "vkGetMemoryFdKHR") == nullptr);   // what ExportMemoryFd is given
        const ExportableMemory none{};
        const int outcome = ExportOutcome(gpu.device, none);
        CHECK_MESSAGE(outcome != 1, "ExportMemoryFd did not answer FeatureUnsupported");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Memory exported by one device is read and written by another",
         "The bytes are the same bytes: a write through one device is read through the other. Each device's GPU "
         "writes and reads them, by copies: a "
         "buffer made for export need not allow memory the CPU can map. The test runs through an NT handle, which it "
         "closes as soon as the import is made: the imported memory holds its own reference.",
         "AllocateExportable with VkExportMemoryAllocateInfo; ExportMemoryWin32; ImportMemoryWin32 into a second "
         "device, with the exporter's size and type.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanShare(), "the GPU cannot export and import this system's opaque memory handles");
    FRG_REQUIRE_GPU_SUPPORT(!SharesDedicatedOnly(), "the GPU shares this memory only as a dedicated allocation, which "
                                                    "the course's import does not make");
    const FRG::Test::ValidationWatch watch;
    {
        const std::unique_ptr<FRG::Test::Kit> a = MakeSharingKit(), b = MakeSharingKit();
        const VkDevice da = a->gpu.device.Handle(), db = b->gpu.device.Handle();
        const VkBuffer from = MakeSharedBuffer(a->gpu.device), to = MakeSharedBuffer(b->gpu.device);
        Result<ExportableMemory> m = AllocateExportable(a->gpu.device, from, 0u, false, kNative);
        REQUIRE_MESSAGE(m, (m ? "" : m.GetError().Detail()));
        REQUIRE(vkBindBufferMemory(da, from, m->memory, 0u) == VK_SUCCESS);
        // The exporter's GPU writes 1 to 256 into the 256 words, then lets the memory go to the other device.
        std::vector<uint32_t> words(256u);
        for (uint32_t i = 0; i < 256u; ++i) words[i] = i + 1u;
        FRG::Test::Run(*a, [&](VkCommandBuffer cb) {
            vkCmdUpdateBuffer(cb, from, 0u, 1024u, words.data());
            Hand(cb, from, a->gpu.device.GraphicsQueue().FamilyIndex(), VK_QUEUE_FAMILY_EXTERNAL,
                 VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE,
                 VK_ACCESS_2_NONE);
        });
        Result<ExportedMemory> e = Export(a->gpu.device, *m);
        REQUIRE_MESSAGE(e, (e ? "" : e.GetError().Detail()));
        // Before anything is imported: an import of the wrong size would be bound and copied past its end.
        REQUIRE(e->handleType == kNative);
#ifdef _WIN32
        REQUIRE(e->win32Handle != nullptr);
#else
        REQUIRE(e->fd >= 0);
#endif
        REQUIRE(e->allocationSize == m->allocationSize);
        REQUIRE(e->memoryTypeIndex == m->memoryTypeIndex);
        Result<VkDeviceMemory> imported = Import(b->gpu.device, *e, kNative);
        REQUIRE_MESSAGE(imported, (imported ? "" : imported.GetError().Detail()));
#ifdef _WIN32
        CHECK(e->win32Handle != nullptr);   // still the caller's: an import from a Windows handle does not take it
#else
        CHECK(e->fd == -1);                 // Vulkan's now: a successful import takes the descriptor
#endif
        Release(*e);                        // closed now; the memory holds its own reference to the payload
        REQUIRE(vkBindBufferMemory(db, to, *imported, 0u) == VK_SUCCESS);
        // The importer's GPU reads what the exporter's wrote, then writes 1000 into word 1.
        const uint32_t thousand = 1000u;
        const std::vector<uint32_t> atB = Through(*b, to, [&](VkCommandBuffer cb) {
            vkCmdUpdateBuffer(cb, to, 4u, 4u, &thousand);
        });
        CHECK(atB[0] == 1u);
        CHECK(atB[255] == 256u);
        // And the exporter's GPU reads the importer's 1000.
        const std::vector<uint32_t> atA = Through(*a, from);
        CHECK(atA[1] == 1000u);
        CHECK(atA[0] == 1u);
        vkDestroyBuffer(db, to, nullptr);
        vkFreeMemory(db, *imported, nullptr);
        vkDestroyBuffer(da, from, nullptr);
        vkFreeMemory(da, m->memory, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An import the check refuses imports nothing, and the fd stays the caller's",
         "A failed import has not taken the descriptor: it is still the caller's to close or to pass on. A layer need "
         "not report vkAllocateMemory importing a wrong size, so the check comes first. The test runs through an NT "
         "handle.",
         "ValidateMemoryImport before vkAllocateMemory; its problems as InvalidArgument; exported.fd and win32Handle "
         "untouched.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanShare(), "the GPU cannot export and import this system's opaque memory handles");
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu a = MakeSharingGpu();
        const VkBuffer from = MakeSharedBuffer(a.device);
        Result<ExportableMemory> m = AllocateExportable(a.device, from, 0u, SharesDedicatedOnly(), kNative);
        REQUIRE_MESSAGE(m, (m ? "" : m.GetError().Detail()));
        Result<ExportedMemory> e = Export(a.device, *m);
        REQUIRE_MESSAGE(e, (e ? "" : e.GetError().Detail()));
        const ExportedMemory before = *e;
        e->ids.driver[0] ^= 0xFFu;   // as if from another driver
        Result<VkDeviceMemory> refused = Import(a.device, *e, 0u);
        REQUIRE_FALSE(refused);
        CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(refused.GetError().Detail().find("driverUUID") != std::string::npos);
        CHECK(refused.GetError().Detail().find("; ") != std::string::npos);   // and the buffer's handle types
        CHECK(e->fd == before.fd);
        CHECK(e->win32Handle == before.win32Handle);
        Release(*e);
        vkDestroyBuffer(a.device.Handle(), from, nullptr);
        vkFreeMemory(a.device.Handle(), m->memory, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An import Vulkan refuses imports nothing, and the fd stays the caller's",
         "The specification passes ownership on \"a successful import\": a descriptor vkAllocateMemory refuses is "
         "still the caller's.",
         "vkAllocateMemory's failure as VulkanCallFailed; exported.fd set to -1 only after the call succeeded.")
{
    FRG_REQUIRE_GPU();
#ifdef _WIN32
    FRG_REQUIRE_GPU_SUPPORT(false, "a file descriptor import, which this test makes, is not tested on Windows");
#else
    FRG_REQUIRE_GPU_SUPPORT(CanShare(), "the GPU cannot export and import this system's opaque memory handles");
    // No ValidationWatch: the import is invalid on purpose, and a layer may say so.
    FRG::Test::Gpu a = MakeSharingGpu();
    const VkBuffer from = MakeSharedBuffer(a.device);
    Result<ExportableMemory> m = AllocateExportable(a.device, from, 0u, SharesDedicatedOnly(), kNative);
    REQUIRE_MESSAGE(m, (m ? "" : m.GetError().Detail()));
    Result<ExportedMemory> e = Export(a.device, *m);
    REQUIRE_MESSAGE(e, (e ? "" : e.GetError().Detail()));
    // A descriptor that is no memory: every rule the check knows holds, and vkAllocateMemory refuses it.
    int ends[2]{-1, -1};
    REQUIRE(pipe(ends) == 0);
    close(e->fd);
    e->fd = ends[0];
    Result<VkDeviceMemory> refused = Import(a.device, *e, kNative);
    REQUIRE_FALSE(refused);
    CHECK(refused.GetError().Code() == ErrorCode::VulkanCallFailed);
    CHECK(e->fd == ends[0]);
    close(ends[0]);
    close(ends[1]);
    vkDestroyBuffer(a.device.Handle(), from, nullptr);
    vkFreeMemory(a.device.Handle(), m->memory, nullptr);
#endif
}

FRG_TEST("Exportable memory is of a type the buffer allows, with what was asked for",
         "An export must be importable as it was made; a memory type the buffer does not allow would fail the bind "
         "on both sides. The properties asked for are those of the last type the buffer allows, leaving out AMD's "
         "device-coherent types, so that the answer is there on every GPU: a buffer made for export need not allow one "
         "the CPU can map.",
         "The first type in the requirements' memoryTypeBits with every property asked for; none: FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanShare(), "the GPU cannot export and import this system's opaque memory handles");
    const bool dedicated = SharesDedicatedOnly();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu a = MakeSharingGpu();
        const VkBuffer from = MakeSharedBuffer(a.device);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(a.device.Handle(), from, &r);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(a.device.PhysicalHandle(), &mp);
        // The last type the buffer allows, leaving out AMD's device-coherent and uncached types: allocating one needs the
        // deviceCoherentMemory feature, which the course never enables. The specification lists those types last.
        const VkMemoryPropertyFlags amd = VK_MEMORY_PROPERTY_DEVICE_COHERENT_BIT_AMD | VK_MEMORY_PROPERTY_DEVICE_UNCACHED_BIT_AMD;
        uint32_t last = mp.memoryTypeCount;
        for (uint32_t t = 0; t < mp.memoryTypeCount; ++t)
            if (((r.memoryTypeBits >> t) & 1u) && (mp.memoryTypes[t].propertyFlags & amd) == 0u) last = t;
        REQUIRE_MESSAGE(last < mp.memoryTypeCount, "the buffer allows no memory type the course can allocate");
        const VkMemoryPropertyFlags asked = mp.memoryTypes[last].propertyFlags;
        Result<ExportableMemory> m = AllocateExportable(a.device, from, asked, dedicated, kNative);
        REQUIRE_MESSAGE(m, (m ? "" : m.GetError().Detail()));
        CHECK(((r.memoryTypeBits >> m->memoryTypeIndex) & 1u) == 1u);
        CHECK((mp.memoryTypes[m->memoryTypeIndex].propertyFlags & asked) == asked);
        CHECK(m->allocationSize == r.size);
        for (uint32_t t = 0; t < m->memoryTypeIndex; ++t)   // the first that fits
            CHECK_FALSE((((r.memoryTypeBits >> t) & 1u) && (mp.memoryTypes[t].propertyFlags & asked) == asked));
        Result<ExportableMemory> impossible = AllocateExportable(a.device, from, VK_MEMORY_PROPERTY_PROTECTED_BIT | asked, dedicated, kNative);
        REQUIRE_FALSE(impossible);
        CHECK(impossible.GetError().Code() == ErrorCode::FeatureUnsupported);
        vkDestroyBuffer(a.device.Handle(), from, nullptr);
        vkFreeMemory(a.device.Handle(), m->memory, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
