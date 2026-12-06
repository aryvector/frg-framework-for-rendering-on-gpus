// MeshUpload.hpp - a colleague's start-up loader. "Uploads a mesh and returns a fence. The caller waits on the fence
// before drawing, so the upload is always finished in time."
#pragma once
#include <Resources/Buffer.hpp>
#include <Devices/Device.hpp>
#include <Commands/Command.hpp>
#include <Sync/Sync.hpp>

struct PendingUpload final
{
    FRG::Sync::Fence  fence;      // signalled when the copy has run
    FRG::Resources::Buffer staging;    // the copy reads it until then
};

inline FRG::Core::Result<PendingUpload> UploadMesh(const FRG::Devices::Device& device, FRG::GpuMemory::MemoryAllocator& allocator, FRG::Commands::CommandPool& pool,
                                          FRG::Resources::Buffer& destination, std::span<const std::byte> bytes)
{
    auto allocated = pool.AllocatePrimary();
    if (!allocated) return allocated.GetError();
    const VkCommandBuffer cb = *allocated;
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
    auto staged = FRG::Resources::StageUpload(device, allocator, cb, destination, bytes);
    if (!staged) return staged.GetError();
    FRG::Resources::Buffer staging = std::move(*staged);
    vkEndCommandBuffer(cb);

    auto made = FRG::Sync::FenceBuilder().Build(device);
    if (!made) return made.GetError();
    FRG::Sync::Fence done = std::move(*made);
    VkCommandBufferSubmitInfo cbInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    cbInfo.commandBuffer = cb;
    VkSubmitInfo2 submit{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    submit.commandBufferInfoCount = 1u;
    submit.pCommandBufferInfos    = &cbInfo;
    const FRG::Core::Result<void> sent = device.GraphicsQueue().Submit(submit, done.Handle());
    if (!sent) return sent.GetError();
    return PendingUpload{std::move(done), std::move(staging)};
}
