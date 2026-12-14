// fixit 01d - "The loader is correct: the caller waits on the fence." Run it, read what it reports, fix MeshUpload.hpp.
// main.cpp uploads one large mesh (32 MiB), then checks one rule before it waits: the
// staging buffer the copy reads must still exist until the fence says the copy has run.
#include "MeshUpload.hpp"
#include "UploadCheck.hpp"
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdio>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 01d").SetValidation(true).Build();
    if (!instance) { std::printf("no instance\n"); return 2; }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    FRG::Commands::CommandPoolDesc poolDesc;
    poolDesc.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, poolDesc);
    if (!allocator || !pool) { std::printf("no allocator or pool\n"); return 2; }

    const std::vector<float> vertices(8u << 20, 0.5f);                                    // 32 MiB of vertex data
    auto mesh = FRG::Resources::BufferBuilder().SetSize(vertices.size() * sizeof(float)).SetMemory(FRG::GpuMemory::MemoryUsage::DeviceLocal)
                    .AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetDebugName("mesh").Build(*device, *allocator);
    if (!mesh) { std::printf("no mesh buffer\n"); return 2; }

    const uint64_t before = allocator->Stats().liveAllocations;                          // the mesh
    auto uploaded = UploadMesh(*device, *allocator, *pool, *mesh, std::as_bytes(std::span(vertices)));
    if (!uploaded) { std::printf("upload failed\n"); return 1; }
    const uint64_t after = allocator->Stats().liveAllocations;
    const bool copied = UploadDone(*uploaded);

    std::printf("live allocations: %llu before the upload, %llu after it returned; the copy has %s\n",
                (unsigned long long)before, (unsigned long long)after, copied ? "run" : "not run yet");
    bool ok = true;
    if (after <= before && !copied) {
        std::printf("ERROR: the staging buffer went back to the allocator while the copy that reads it had not run\n");
        ok = false;
    }
    if (!WaitForUpload(*uploaded)) { std::printf("wait failed\n"); return 1; }        // the caller waits before drawing
    vkDeviceWaitIdle(device->Handle());
    if (FRG::Core::ValidationErrorsOnThisThread() != 0) { std::printf("ERROR: the validation layer reported errors\n"); ok = false; }
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
