// fixit 15a - "Our write helper checks its bounds." Run it, read what it reports, and fix VertexWrite.hpp.
// main.cpp asks FitsIn about four writes into a 256-byte buffer, and says what it expected for each. Only the writes
// FitsIn should accept are then made for real, through WriteVertices, and read back through the mapping.
#include "VertexWrite.hpp"
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdint>
#include <cstdio>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 15a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance\n"); return 2; }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    if (!allocator) { std::printf("no allocator\n"); return 2; }
    auto buffer = FRG::Resources::BufferBuilder().SetSize(256u).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
                      .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).SetDebugName("vertices").Build(*device, *allocator);
    if (!buffer || !buffer->IsHostVisible()) { std::printf("no host-visible buffer\n"); return 2; }

    struct Case { VkDeviceSize offset, count; bool fits; const char* what; };
    const Case cases[] = {
        {0u, 256u, true, "256 bytes at offset 0, the whole buffer"},
        {200u, 64u, false, "64 bytes at offset 200, 8 past the end"},
        {UINT64_MAX - 3u, 8u, false, "8 bytes at offset 18446744073709551612, far past the end"},
        {256u, 0u, true, "0 bytes at offset 256, nothing at the very end"},
    };
    bool ok = true;
    for (const Case& c : cases) {
        const bool said = FitsIn(buffer->Size(), c.offset, c.count);
        std::printf("%-60s FitsIn says %-5s expected %s\n", c.what, said ? "true" : "false", c.fits ? "true" : "false");
        if (said != c.fits) ok = false;
    }

    std::vector<std::byte> bytes(256u);
    for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = static_cast<std::byte>(i * 7u);
    for (const Case& c : cases) {
        if (!c.fits) continue;                                       // only what must fit is written for real
        if (!WriteVertices(*buffer, std::span(bytes).first(c.count), c.offset)) { std::printf("a write that fits was refused\n"); ok = false; }
    }
    if (std::memcmp(buffer->MappedData(), bytes.data(), 256u) != 0) { std::printf("ERROR: the buffer does not hold what was written\n"); ok = false; }
    if (FRG::Core::ValidationErrorsOnThisThread() != 0) { std::printf("ERROR: the validation layer reported errors\n"); ok = false; }
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
