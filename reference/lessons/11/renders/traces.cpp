// Lesson 11's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 11 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// They run against the lesson's own answer (answer/src/GpuMemory/MemoryAllocator.cpp, linked before the reference
// engine, which supplies the earlier lessons); the GPU traces run on this machine's lavapipe, with validation layer
// 1.4.357, through the engine's own Instance and Device.
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;

// ---- what the allocator asks of Vulkan, seen from outside: every vkAllocateMemory counted, every vkFreeMemory recorded.
// These definitions take the place of the loader's for the calls the allocator makes; each forwards to the real function,
// which vkGetDeviceProcAddr gives (the layer's, then the driver's).
static int g_allocations = 0;
static std::vector<VkDeviceMemory> g_freed;
extern "C" VKAPI_ATTR VkResult VKAPI_CALL vkAllocateMemory(VkDevice device, const VkMemoryAllocateInfo* info,
                                                           const VkAllocationCallbacks* callbacks, VkDeviceMemory* memory)
{
    ++g_allocations;
    const auto real = reinterpret_cast<PFN_vkAllocateMemory>(vkGetDeviceProcAddr(device, "vkAllocateMemory"));
    return real(device, info, callbacks, memory);
}
extern "C" VKAPI_ATTR void VKAPI_CALL vkFreeMemory(VkDevice device, VkDeviceMemory memory, const VkAllocationCallbacks* callbacks)
{
    g_freed.push_back(memory);
    const auto real = reinterpret_cast<PFN_vkFreeMemory>(vkGetDeviceProcAddr(device, "vkFreeMemory"));
    real(device, memory, callbacks);
}
static bool Freed(VkDeviceMemory m) { return std::find(g_freed.begin(), g_freed.end(), m) != g_freed.end(); }

// ---- a device as Lesson 10 makes one, with the validation layer on (what the tests' MakeGpu does)
struct Gpu
{
    Instance instance;   // first: destroyed last
    Device   device;
};
static std::unique_ptr<Gpu> MakeGpu(bool deviceAddresses = false)
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 11 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    if (deviceAddresses) builder.SetBufferDeviceAddress(true);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    return std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value()});
}

// ---- a log sink for the lines a trace claims
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::AddSink(sink); }
    ~Captured() { Log::ClearSinks(); }
    bool Has(LogLevel level, const std::string& text) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.level == level && r.message == text) return true;
        return false;
    }
    bool HasLevel(LogLevel level) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.level == level) return true;
        return false;
    }
};

// ---- Lesson 01's test types, for Step 7's reminder (frg/tests/Test01UniqueHandle.cpp)
struct CountingDeleter
{
    int* destroyCount = nullptr;
    void operator()(int) const noexcept { if (destroyCount) ++*destroyCount; }
};
using Handle = FRG::Core::UniqueHandle<int, CountingDeleter>;

// =====================================================================================================================
// Step 1: one buffer, by numbers (the table), with raw Vulkan on this machine
TRACE(byhand_step1_one_buffer)
{
    auto gpu = MakeGpu();
    const VkDevice d = gpu->device.Handle();
    VkBufferCreateInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; bi.size = 1000; bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    VkBuffer buffer = VK_NULL_HANDLE;
    const VkResult created = vkCreateBuffer(d, &bi, nullptr, &buffer);
    CHECK(created == VK_SUCCESS);
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(d, buffer, &req);
    CHECK(req.size == 1000 && req.alignment == 64 && req.memoryTypeBits == 0x1);
    VkMemoryAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO; ai.allocationSize = 1000; ai.memoryTypeIndex = 0;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    const VkResult allocated = vkAllocateMemory(d, &ai, nullptr, &memory);
    CHECK(allocated == VK_SUCCESS);
    const uint64_t errors = ValidationErrorsOnThisThread();
    const VkResult bound = vkBindBufferMemory(d, buffer, memory, 0);
    CHECK(bound == VK_SUCCESS);
    CHECK(ValidationErrorsOnThisThread() == errors);
    vkDestroyBuffer(d, buffer, nullptr);
    vkFreeMemory(d, memory, nullptr);
    // the limit Step 1 quotes for this machine
    CHECK(gpu->device.Properties().limits.maxMemoryAllocationCount == 4294967295u);
}

// Step 2: one block, by numbers
TRACE(step2_list)
{
    FreeList list{1024};            // free: {0, 1024}
    CHECK(list.TotalFree() == 1024 && list.RangeCount() == 1);
    auto a = list.Take(256, 1);     // a holds 0.      free: {256, 768}
    CHECK(a && *a == 0 && list.TotalFree() == 768 && list.RangeCount() == 1 && list.LargestFree() == 768);
    { FreeList probe = list; CHECK(probe.Take(768, 1) == VkDeviceSize{256}); }   //~
    auto b = list.Take(256, 1);     // b holds 256.    free: {512, 512}
    CHECK(b && *b == 256 && list.TotalFree() == 512 && list.RangeCount() == 1 && list.LargestFree() == 512);
    { FreeList probe = list; CHECK(probe.Take(512, 1) == VkDeviceSize{512}); }   //~
    list.Give(*a, 256);             // free: {0, 256} {512, 512}
    CHECK(list.RangeCount() == 2 && list.TotalFree() == 768 && list.LargestFree() == 512);
    { FreeList probe = list; CHECK(probe.Take(256, 1) == VkDeviceSize{0} && probe.Take(512, 1) == VkDeviceSize{512}); }   //~
    list.Give(*b, 256);             // free: {0, 1024}, one range again
    CHECK(list.RangeCount() == 1 && list.TotalFree() == 1024 && list.LargestFree() == 1024);
}

// Step 3: "3 bytes at offset 0, then Step 1's buffer at offset 64. 1003 bytes in use, not 1064": Step 14's trace checks it.

// Step 4's figure: a, c, then b
TRACE(byhand_step4_merge)
{
    FreeList list{1024};
    auto a = list.Take(256, 1); auto b = list.Take(256, 1); auto c = list.Take(256, 1);
    CHECK(*a == 0 && *b == 256 && *c == 512 && list.RangeCount() == 1);
    list.Give(*a, 256); CHECK(list.RangeCount() == 2);
    list.Give(*c, 256); CHECK(list.RangeCount() == 2 && list.LargestFree() == 512);
    list.Give(*b, 256); CHECK(list.RangeCount() == 1 && list.LargestFree() == 1024);
}

// Step 5: FindMemoryType, again
TRACE(step5_find)
{
    auto gpu = MakeGpu();                                   //~
    const Device& device = gpu->device;                     //~
    Result<uint32_t> found = device.FindMemoryType(0x1, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);   // found holds 0
    CHECK(found && *found == 0);
    Result<uint32_t> none = device.FindMemoryType(0x0, 0);      // none holds a NotSupported error: no bit set
    CHECK(!none && none.GetError().Code() == ErrorCode::NotSupported);
}

// Step 5: "there is one memory type, type 0, and it has every property at once"
TRACE(byhand_step5_types)
{
    auto gpu = MakeGpu();
    VkPhysicalDeviceMemoryProperties m{};
    vkGetPhysicalDeviceMemoryProperties(gpu->device.PhysicalHandle(), &m);
    CHECK(m.memoryTypeCount == 1);
    CHECK(m.memoryTypes[0].propertyFlags == (VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                             VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT));
}

// Step 6's second figure: a structure whose pNext points at its own member, copied
TRACE(byhand_step6_dangling)
{
    struct Returned { VkMemoryAllocateInfo info{}; VkMemoryAllocateFlagsInfo flags{}; };
    Returned original;
    original.info.pNext = &original.flags;
    Returned copy = original;
    CHECK(copy.info.pNext == &original.flags && copy.info.pNext != &copy.flags);
}

// Step 7: Lesson 01's move, again
TRACE(step7_move)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {                                                       //~
    Handle source{7, counting};           // source: [7]
    CHECK(source.Get() == 7);
    Handle target{std::move(source)};     // target: [7]    source: [empty]
    CHECK(target.Get() == 7 && !source && count == 0);
    }                                                       //~
    CHECK(count == 1);
}

// Step 7's Deeper: "a moved std::vector is left empty (MSVC's standard library does that)", for a move-constructed
// vector, as a defaulted move constructor makes it, and for a move-assigned one
TRACE(byhand_step7_vector)
{
    std::vector<int> source{1, 2, 3};
    std::vector<int> target{std::move(source)};
    CHECK(target.size() == 3 && source.empty());
    std::vector<int> other{4, 5};
    target = std::move(other);
    CHECK(target.size() == 2 && other.empty());
}

// Step 9: the fresh list
TRACE(step9_fresh)
{
    FreeList fresh{1024};                          // free: {0, 1024}
    VkDeviceSize total = fresh.TotalFree();        // total is 1024
    CHECK(total == 1024);
    VkDeviceSize largest = fresh.LargestFree();    // largest is 1024
    CHECK(largest == 1024);
    size_t count = fresh.RangeCount();             // count is 1
    CHECK(count == 1);
}

// Step 9: the further cases and the By-hand answers
TRACE(byhand_step9)
{
    FreeList two{1024};                                     // the test's list: {0, 512} {768, 256}
    auto big = two.Take(512, 1);
    auto between = two.Take(256, 1);
    CHECK(between == VkDeviceSize{512});
    two.Give(*big, 512);
    CHECK(two.TotalFree() == 768 && two.LargestFree() == 512 && two.RangeCount() == 2);
    WRONG("largest_is_last", two.LargestFree() == 256);
    FreeList full{256};
    auto all = full.Take(256, 1);
    CHECK(all == VkDeviceSize{0});
    CHECK(full.TotalFree() == 0 && full.LargestFree() == 0 && full.RangeCount() == 0);
    FreeList zero{0};
    CHECK(zero.TotalFree() == 0 && zero.LargestFree() == 0 && zero.RangeCount() == 0);
    WRONG("ctor_always_range", zero.RangeCount() == 1 && zero.TotalFree() == 0);
}

// Step 10: Step 3's figure as code
TRACE(step10_take)
{
    FreeList list{300};                    // free: {0, 300}
    auto first = list.Take(10, 1);         // first holds 0.     free: {10, 290}
    CHECK(first == VkDeviceSize{0} && list.TotalFree() == 290 && list.RangeCount() == 1);
    { FreeList probe = list; CHECK(probe.Take(290, 1) == VkDeviceSize{10}); }   //~
    auto big = list.Take(64, 256);         // big holds nothing: from 256, only 44 bytes are left
                                           //                    free: {10, 290}
    CHECK(!big && list.TotalFree() == 290 && list.RangeCount() == 1);
    { FreeList probe = list; CHECK(probe.Take(290, 1) == VkDeviceSize{10}); }   //~
    WRONG("size_before_align", big == VkDeviceSize{256});
    auto fits = list.Take(44, 256);        // fits holds 256.    free: {10, 246}
    CHECK(fits == VkDeviceSize{256} && list.TotalFree() == 246 && list.RangeCount() == 1);
    { FreeList probe = list; CHECK(probe.Take(246, 1) == VkDeviceSize{10}); }   //~
}

// Step 10: the further cases, row by row, and the By-hand answers
TRACE(byhand_step10)
{
    { FreeList l{1024}; auto r0 = l.Take(256, 1); CHECK(r0 == VkDeviceSize{0}); CHECK(l.RangeCount() == 1 && l.TotalFree() == 768);
      FreeList p = l; CHECK(p.Take(768, 1) == VkDeviceSize{256}); }
    { FreeList l{256}; auto r0 = l.Take(256, 1); CHECK(r0 == VkDeviceSize{0});
      CHECK(l.RangeCount() == 0 && l.TotalFree() == 0 && l.LargestFree() == 0);
      FreeList p = l; auto one = p.Take(1, 1);
      CHECK(!one);
      WRONG("zero_range_kept", l.TotalFree() == 0 && l.LargestFree() == 0 && l.RangeCount() == 1 && !one); }
    { FreeList l{1024}; auto r0 = l.Take(10, 1); CHECK(r0 == VkDeviceSize{0});          // {10, 1014}
      auto r1 = l.Take(64, 256); CHECK(r1 == VkDeviceSize{256});
      CHECK(l.RangeCount() == 2 && l.TotalFree() == 950 && l.LargestFree() == 704);
      FreeList p = l; CHECK(p.Take(246, 1) == VkDeviceSize{10} && p.Take(704, 1) == VkDeviceSize{320}); }
    { FreeList l{128}; auto r0 = l.Take(256, 1); CHECK(!r0); CHECK(l.TotalFree() == 128 && l.RangeCount() == 1); }
    { FreeList l{1024}; auto r0 = l.Take(1, 1); CHECK(r0 == VkDeviceSize{0});           // {1, 1023}
      const VkDeviceSize huge = ~VkDeviceSize{0} - 8u;
      CHECK(huge + 9u == 0u);                                                           // 2^64 - 9
      CHECK(VkDeviceSize{15} + huge == 6u);                                             // the sum wraps to 6
      auto r = l.Take(huge, 16);
      CHECK(!r && l.TotalFree() == 1023 && l.RangeCount() == 1);
      WRONG("one_sum", r == VkDeviceSize{16}); }
    { FreeList l{1024}; auto r0 = l.Take(0, 16); CHECK(!r0); CHECK(l.TotalFree() == 1024 && l.RangeCount() == 1); }
    { FreeList l{1024}; auto r0 = l.Take(8, 0); CHECK(r0 == VkDeviceSize{0}); CHECK(l.TotalFree() == 1016 && l.RangeCount() == 1);
      FreeList p = l; CHECK(p.Take(1016, 1) == VkDeviceSize{8}); }
    // Step 10, By hand 4: the rest goes right after the padding
    { FreeList l{1024}; auto a = l.Take(512, 1); auto b = l.Take(256, 1);
      CHECK(a == VkDeviceSize{0} && b == VkDeviceSize{512});
      l.Give(*a, 512);                                                                  // {0, 512} {768, 256}
      auto r0 = l.Take(10, 1); auto r1 = l.Take(64, 256);
      CHECK(r0 == VkDeviceSize{0} && r1 == VkDeviceSize{256});
      l.Give(*r1, 64);
      CHECK(l.RangeCount() == 2 && l.TotalFree() == 502 + 256);
      { FreeList q = l; CHECK(q.Take(502, 1) == VkDeviceSize{10} && q.Take(256, 1) == VkDeviceSize{768}); }
      WRONG("rest_at_end", l.RangeCount() == 3 && l.TotalFree() == 502 + 256);
      { FreeList q = l; WRONG("rest_at_end", q.Take(310, 1) == VkDeviceSize{10} && q.Take(256, 1) == VkDeviceSize{768} && q.Take(192, 1) == VkDeviceSize{320}); } }
    // Step 10, By hand 1: the 64 bytes from 256 would run to 320, past the end at 300
    CHECK(256 + 64 == 320);
}

// Step 11: Step 4's figure as code
TRACE(step11_give)
{
    FreeList list{1024};
    auto a = list.Take(256, 1);     // a holds 0
    CHECK(a == VkDeviceSize{0});
    auto b = list.Take(256, 1);     // b holds 256
    CHECK(b == VkDeviceSize{256});
    auto c = list.Take(256, 1);     // c holds 512.    free: {768, 256}
    CHECK(c == VkDeviceSize{512} && list.RangeCount() == 1 && list.TotalFree() == 256);
    { FreeList p = list; CHECK(p.Take(256, 1) == VkDeviceSize{768}); }   //~
    list.Give(*a, 256);             // free: {0, 256} {768, 256}
    CHECK(list.RangeCount() == 2 && list.TotalFree() == 512 && list.LargestFree() == 256);
    { FreeList p = list; CHECK(p.Take(256, 1) == VkDeviceSize{0} && p.Take(256, 1) == VkDeviceSize{768}); }   //~
    WRONG("merge_untouching", list.RangeCount() == 1 && list.TotalFree() == 512 && list.LargestFree() == 512);
    { FreeList p = list; WRONG("merge_untouching", p.Take(512, 1) == VkDeviceSize{0}); }   //~
    list.Give(*c, 256);             // free: {0, 256} {512, 512}
    CHECK(list.RangeCount() == 2 && list.TotalFree() == 768 && list.LargestFree() == 512);
    { FreeList p = list; CHECK(p.Take(256, 1) == VkDeviceSize{0} && p.Take(512, 1) == VkDeviceSize{512}); }   //~
    list.Give(*b, 256);             // free: {0, 1024}
    CHECK(list.RangeCount() == 1 && list.TotalFree() == 1024 && list.LargestFree() == 1024);
    WRONG("merge_after_only", list.RangeCount() == 2 && list.TotalFree() == 1024 && list.LargestFree() == 768);
    { FreeList p = list; WRONG("merge_after_only", p.Take(256, 1) == VkDeviceSize{0} && p.Take(768, 1) == VkDeviceSize{256}); }   //~
}

// Step 11: the further cases, and the 200 rounds
TRACE(byhand_step11)
{
    { FreeList l{4096};                                     // one round, stopped in the middle
      auto a = l.Take(128, 64); auto b = l.Take(512, 256);
      CHECK(a == VkDeviceSize{0} && b == VkDeviceSize{256});
      CHECK(l.RangeCount() == 2 && l.TotalFree() == 128 + 3328);
      FreeList p = l; CHECK(p.Take(128, 1) == VkDeviceSize{128} && p.Take(3328, 1) == VkDeviceSize{768});
      l.Give(256, 512);
      CHECK(l.RangeCount() == 1 && l.TotalFree() == 3968);
      FreeList q = l; CHECK(q.Take(3968, 1) == VkDeviceSize{128}); }
    { FreeList l{1024}; auto r0 = l.Take(128, 1); auto r1 = l.Take(128, 1);
      CHECK(r0 == VkDeviceSize{0} && r1 == VkDeviceSize{128});
      l.Give(0, 128);                                       // {0, 128} and {256, 768}, 128 in use between
      CHECK(l.RangeCount() == 2 && l.TotalFree() == 896); }
    { FreeList l{1024}; l.Give(512, 0); CHECK(l.RangeCount() == 1 && l.TotalFree() == 1024); }
    { FreeList l{4096};
      for (int round = 0; round < 200; ++round) {
          auto a = l.Take(128, 64); auto b = l.Take(512, 256);
          if (!a || !b) break;
          l.Give(*b, 512); l.Give(*a, 128);
      }
      CHECK(l.TotalFree() == 4096 && l.RangeCount() == 1);
      WRONG("merge_after_only", l.RangeCount() == 2); }
}

// Step 12: the allocate info
TRACE(step12_info)
{
    VkMemoryPriorityAllocateInfoEXT priority{};
    priority.sType = VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT;
    AllocatorDesc desc;
    desc.allocateFlags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    desc.extensionStructs = {&priority};
    VkMemoryAllocateFlagsInfo flags{};          // storage the caller keeps
    VkMemoryAllocateInfo info = MakeMemoryAllocateInfo(desc, 1 << 20, 3, flags);
        // info:  sType MEMORY_ALLOCATE_INFO, 1 MiB, memory type 3.    info.pNext is &flags
        // flags: sType MEMORY_ALLOCATE_FLAGS_INFO, the device-address bit.    flags.pNext is &priority
    CHECK(info.sType == VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO && info.allocationSize == (1u << 20) && info.memoryTypeIndex == 3);
    CHECK(info.pNext == &flags);
    CHECK(flags.sType == VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO && flags.flags == VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    CHECK(flags.pNext == &priority && priority.pNext == nullptr);
}

// Step 12: the further cases, and By hand 2
TRACE(byhand_step12_info)
{
    VkMemoryPriorityAllocateInfoEXT priority{};
    priority.sType = VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT;
    AllocatorDesc plain; plain.extensionStructs = {&priority};
    VkMemoryAllocateFlagsInfo unused{};
    unused.deviceMask = 7;                                  // as the caller made it
    CHECK(MakeMemoryAllocateInfo(plain, 64, 0, unused).pNext == &priority);
    CHECK(unused.sType == 0 && unused.flags == 0 && unused.deviceMask == 7 && unused.pNext == nullptr);
    CHECK(MakeMemoryAllocateInfo(AllocatorDesc{}, 64, 0, unused).pNext == nullptr);
}

// Step 12: the builder
TRACE(step12_builder)
{
    VkMemoryPriorityAllocateInfoEXT priority{};              //~
    priority.sType = VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT;   //~
    int asserts = 0;   SetAssertHandler([&asserts](const AssertionInfo&) { ++asserts; });
    AllocatorBuilder b;
    b.SetBlockSize(16 << 20);                                // blockSize: 16 MiB
    CHECK(b.Desc().blockSize == (16u << 20));
    b.SetDeviceAddresses(true);                              // allocateFlags: DEVICE_ADDRESS
    CHECK(b.Desc().allocateFlags == VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    b.AddAllocateFlags(VK_MEMORY_ALLOCATE_DEVICE_MASK_BIT);  // allocateFlags: DEVICE_ADDRESS and DEVICE_MASK
    CHECK(b.Desc().allocateFlags == (VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT | VK_MEMORY_ALLOCATE_DEVICE_MASK_BIT));
    b.SetDeviceAddresses(false);                             // allocateFlags: DEVICE_MASK
    CHECK(b.Desc().allocateFlags == VK_MEMORY_ALLOCATE_DEVICE_MASK_BIT);
    WRONG("clear_all_flags", b.Desc().allocateFlags == 0u);
    b.SetBlockSize(0);                                       // asserts is 1.   blockSize: still 16 MiB
    CHECK(asserts == 1 && b.Desc().blockSize == (16u << 20));
    b.AddExtensionStruct(&priority);                         // extensionStructs: &priority
    CHECK(b.Desc().extensionStructs.size() == 1 && b.Desc().extensionStructs[0] == &priority && asserts == 1);
    SetAssertHandler(nullptr);                               // the default handler again: stop the program
    CHECK(AllocatorDesc{}.blockSize == (64u << 20));         // the default Step 1 and the log line quote
}

// Step 13: Create, the moves, and the destructor
TRACE(step13_moves)
{
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();   //~
    { auto gpu = MakeGpu(); const Device& device = gpu->device; g_freed.clear();   //~
    const int allocationsBefore = g_allocations;                   //~
    Captured log;                                                  //~
    Result<MemoryAllocator> made = MemoryAllocator::Create(device);
        // made holds an allocator: 0 blocks, 0 live allocations. vkAllocateMemory was not called.
        // the log: "Memory allocator created: 64 MiB blocks, device addresses off"
    CHECK(made && made->Stats().blockCount == 0 && made->Stats().liveAllocations == 0 && g_allocations == allocationsBefore);
    CHECK(log.Has(LogLevel::Info, "Memory allocator created: 64 MiB blocks, device addresses off"));
    Allocation x = made->Allocate(1000, 256, ~0u, MemoryUsage::DeviceLocal).Value();
        // made: 1 block of 64 MiB, 1000 bytes used, 1 live allocation
    CHECK(made->Stats().blockCount == 1 && made->Stats().totalBytes == (64u << 20) && made->Stats().usedBytes == 1000);
    CHECK(made->Stats().liveAllocations == 1 && g_allocations == allocationsBefore + 1);
    {
        MemoryAllocator a = std::move(made).Value();    // a: 1 block.    made's allocator: 0 blocks
        CHECK(a.Stats().blockCount == 1 && made->Stats().blockCount == 0);
        MemoryAllocator b = std::move(a);               // b: 1 block.    a: 0 blocks
        CHECK(b.Stats().blockCount == 1 && a.Stats().blockCount == 0);
        b.Free(x);                                      // b: 1 block, 0 live allocations
        CHECK(b.Stats().blockCount == 1 && b.Stats().liveAllocations == 0 && !Freed(x.memory));
    }                                                   // b frees its block; a frees nothing
    CHECK(Freed(x.memory) && std::count(g_freed.begin(), g_freed.end(), x.memory) == 1);
    }                                                              //~
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);   // the device is gone, and the layer reported nothing
    WRONG("destructor_frees_nothing", ValidationErrorsOnThisThread() > errorsBefore && LastValidationErrorOnThisThread().find("VUID-vkDestroyDevice-device-05137") != std::string::npos);
}

// Step 13, By hand 1: "a frees nothing" is also "no device" (its destructor returns at once); and the Stats numbers
TRACE(byhand_step13)
{
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();
    {
        auto gpu = MakeGpu();
        // the table: the log line for other descriptions
        {
            Captured log;
            auto on = AllocatorBuilder().SetDeviceAddresses(true).Build(gpu->device);
            CHECK(on && log.Has(LogLevel::Info, "Memory allocator created: 64 MiB blocks, device addresses on"));
            AllocatorDesc small; small.blockSize = 512u << 10;
            auto half = MemoryAllocator::Create(gpu->device, small);
            CHECK(half && log.Has(LogLevel::Info, "Memory allocator created: 0 MiB blocks, device addresses off"));
        }
        // a moved-from allocator can be asked for its numbers, assigned to, and destroyed
        auto made = MemoryAllocator::Create(gpu->device);
        MemoryAllocator a = std::move(made).Value();
        MemoryAllocator b = std::move(a);
        CHECK(a.Stats().blockCount == 0 && a.Stats().totalBytes == 0);
        a = MemoryAllocator::Create(gpu->device).Value();
        CHECK(a.Stats().blockCount == 0);
    }
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 13: move assignment, with each block named
TRACE(step13_assign)
{
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();   //~
    { auto gpu = MakeGpu(); const Device& device = gpu->device; g_freed.clear();   //~
    MemoryAllocator target = MemoryAllocator::Create(device).Value();
    MemoryAllocator source = MemoryAllocator::Create(device).Value();
    Allocation old = target.Allocate(1000, 256, ~0u, MemoryUsage::DeviceLocal).Value();    // target: block A
    Allocation kept = source.Allocate(2000, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // source: block B
    CHECK(target.Stats().blockCount == 1 && source.Stats().blockCount == 1 && old.memory != kept.memory);
    target = std::move(source);         // block A is freed now.  target: block B, 1 live.  source: 0 blocks
    CHECK(Freed(old.memory) && !Freed(kept.memory));
    CHECK(target.Stats().blockCount == 1 && target.Stats().liveAllocations == 1 && source.Stats().blockCount == 0);
    MemoryAllocator& same = target;     // a second name for target
    target = std::move(same);           // nothing changes.  target: block B, 1 live
    CHECK(target.Stats().blockCount == 1 && target.Stats().liveAllocations == 1 && !Freed(kept.memory));
    WRONG("assign_no_self_check", target.Stats().blockCount == 0 && Freed(kept.memory));
    target.Free(kept);                  // target: block B, 0 live
    CHECK(target.Stats().blockCount == 1 && target.Stats().liveAllocations == 0);
    }                                                              //~
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 14: Step 3's measurement as code
TRACE(step14_allocate)
{
    auto gpu = MakeGpu(); const Device& device = gpu->device;     //~
    MemoryAllocator allocator = MemoryAllocator::Create(device).Value();
    Allocation small = allocator.Allocate(3, 1, ~0u, MemoryUsage::HostVisible).Value();
        // small: block 0, offset 0, 3 bytes, mapped: the block's pointer.     1 block of 64 MiB
    CHECK(small.blockIndex == 0 && small.offset == 0 && small.size == 3 && small.mapped != nullptr);
    CHECK(allocator.Stats().blockCount == 1 && allocator.Stats().totalBytes == (64u << 20));
    Allocation buffer = allocator.Allocate(1000, 64, 0x1, MemoryUsage::HostVisible).Value();
        // buffer: block 0, offset 64, 1000 bytes, mapped: the block's pointer + 64
        // still 1 block: 2 live allocations, 1003 bytes used
    CHECK(buffer.blockIndex == 0 && buffer.offset == 64 && buffer.size == 1000 && buffer.memory == small.memory);
    CHECK(buffer.mapped == static_cast<char*>(small.mapped) + 64);
    CHECK(allocator.Stats().blockCount == 1 && allocator.Stats().liveAllocations == 2 && allocator.Stats().usedBytes == 1003);
    WRONG("block_type_unset", allocator.Stats().blockCount == 1 && buffer.offset == 64 && buffer.mapped != nullptr);
    WRONG("mapped_without_offset", buffer.mapped == small.mapped && buffer.offset == 64);
    allocator.Free(small); allocator.Free(buffer);                 //~
}

// Step 14: the further cases and the By-hand answers
TRACE(byhand_step14)
{
    auto gpu = MakeGpu();
    const Device& device = gpu->device;
    {   // 0 bytes
        auto allocator = MemoryAllocator::Create(device).Value();
        int asserts = 0; SetAssertHandler([&asserts](const AssertionInfo&) { ++asserts; });
        auto none = allocator.Allocate(0, 16, ~0u, MemoryUsage::DeviceLocal);
        SetAssertHandler(nullptr);
        CHECK(asserts == 1 && !none && none.GetError().Code() == ErrorCode::InvalidArgument && allocator.Stats().blockCount == 0);
    }
    {   // no type
        auto allocator = MemoryAllocator::Create(device).Value();
        auto none = allocator.Allocate(256, 16, 0, MemoryUsage::DeviceLocal);
        CHECK(!none && none.GetError().Code() == ErrorCode::NotSupported);
        CHECK(!none && none.GetError().Detail().find("device local") != std::string::npos && allocator.Stats().blockCount == 0);
    }
    {   // five at 256
        auto allocator = MemoryAllocator::Create(device).Value();
        std::vector<VkDeviceSize> offsets;
        std::vector<Allocation> all;
        for (VkDeviceSize size : {1000u, 24u, 4096u, 7u, 500u}) {
            Allocation a = allocator.Allocate(size, 256, ~0u, MemoryUsage::DeviceLocal).Value();
            offsets.push_back(a.offset); all.push_back(a);
        }
        CHECK((offsets == std::vector<VkDeviceSize>{0, 1024, 1280, 5376, 5632}));
        CHECK(allocator.Stats().blockCount == 1 && allocator.Stats().liveAllocations == 5);
        WRONG("live_not_counted", allocator.Stats().liveAllocations == 0);
        allocator.TrimEmptyBlocks();
        CHECK(allocator.Stats().blockCount == 1);
        WRONG("live_not_counted", allocator.Stats().blockCount == 0);
        if (allocator.Stats().blockCount == 1) for (const Allocation& a : all) allocator.Free(a);
    }
    {   // larger than a block
        AllocatorDesc desc; desc.blockSize = 1u << 20;
        auto allocator = MemoryAllocator::Create(device, desc).Value();
        Captured log;
        auto big = allocator.Allocate(3 << 20, 256, ~0u, MemoryUsage::DeviceLocal);
        CHECK(big && allocator.Stats().blockCount == 1 && allocator.Stats().totalBytes == (3u << 20));
        CHECK(log.HasLevel(LogLevel::Warning));
        if (big) allocator.Free(*big);
    }
    {   // By hand 1: device-local on this machine: type 0, mapped, in the host-visible allocation's block
        auto allocator = MemoryAllocator::Create(device).Value();
        Allocation visible = allocator.Allocate(3, 1, ~0u, MemoryUsage::HostVisible).Value();
        Allocation local = allocator.Allocate(1000, 64, 0x1, MemoryUsage::DeviceLocal).Value();
        CHECK(local.blockIndex == visible.blockIndex && local.mapped != nullptr && allocator.Stats().blockCount == 1);
        allocator.Free(visible); allocator.Free(local);
    }
}

// Step 15: the trim test, as a trace
TRACE(step15_trim)
{
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();   //~
    { auto gpu = MakeGpu(); const Device& device = gpu->device; g_freed.clear();   //~
    AllocatorDesc desc;
    desc.blockSize = 1 << 20;                        // 1 MiB blocks
    MemoryAllocator allocator = MemoryAllocator::Create(device, desc).Value();
    Allocation a = allocator.Allocate(900 << 10, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // block 0
    CHECK(a.blockIndex == 0);
    Allocation b = allocator.Allocate(900 << 10, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // block 1
    CHECK(b.blockIndex == 1 && allocator.Stats().blockCount == 2);
    CHECK((1u << 20) - (900u << 10) == (124u << 10));
    allocator.Free(a);                    // block 0: nothing live.  2 blocks, 1 live allocation
    CHECK(allocator.Stats().blockCount == 2 && allocator.Stats().liveAllocations == 1);
    allocator.TrimEmptyBlocks();          // block 0 freed, its slot left empty.  1 block
    CHECK(Freed(a.memory) && !Freed(b.memory) && allocator.Stats().blockCount == 1);
    Allocation c = allocator.Allocate(100, 256, ~0u, MemoryUsage::DeviceLocal).Value();   // block 1, after b
    CHECK(c.blockIndex == 1 && c.memory == b.memory && c.offset >= b.offset + b.size);
    WRONG("trim_erases", c.blockIndex == 0);
    allocator.Free(b);                    // b names block 1, which is still block 1.  1 live allocation
    CHECK(allocator.Stats().liveAllocations == 1);
    WRONG("trim_erases", allocator.Stats().liveAllocations == 2);
    }                                                              //~
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 15: the further cases and By hand 2
TRACE(byhand_step15)
{
    auto gpu = MakeGpu();
    AllocatorDesc desc; desc.blockSize = 1u << 20;
    auto allocator = MemoryAllocator::Create(gpu->device, desc).Value();
    const VkDeviceSize quarter = 256u << 10;
    Allocation q[4];
    for (Allocation& a : q) a = allocator.Allocate(quarter, 256, ~0u, MemoryUsage::DeviceLocal).Value();
    CHECK(allocator.Stats().blockCount == 1 && allocator.Stats().largestFreeRange == 0);
    allocator.Free(q[1]); allocator.Free(q[2]);
    CHECK(allocator.Stats().largestFreeRange == 2 * quarter);
    Allocation half = allocator.Allocate(2 * quarter, 256, ~0u, MemoryUsage::DeviceLocal).Value();
    CHECK(half.offset == quarter && allocator.Stats().blockCount == 1);
    const AllocatorStats before = allocator.Stats();
    allocator.Free(Allocation{});
    const AllocatorStats after = allocator.Stats();
    CHECK(after.blockCount == before.blockCount && after.liveAllocations == before.liveAllocations &&
          after.usedBytes == before.usedBytes && after.largestFreeRange == before.largestFreeRange);
    allocator.Free(q[0]); allocator.Free(q[3]); allocator.Free(half);
    CHECK(allocator.Stats().liveAllocations == 0 && allocator.Stats().largestFreeRange == (1u << 20));
}
