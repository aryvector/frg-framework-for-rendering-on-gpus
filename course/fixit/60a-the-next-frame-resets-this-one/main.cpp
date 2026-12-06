// fixit 60a - "Two threads record each frame, two frames in flight." Run it, read what it reports, and fix Frame.hpp;
// leave main.cpp as it is.
// main.cpp makes your Lesson 60 pools for 2 threads and 2 frames in flight. Frame 0: BeginFrame, then each thread
// records a fill from its pool for the frame, and the two are submitted; the GPU is kept busy with frame 0 (its
// submission waits for a timeline the host raises only at the end), as a slow frame would. Frame 1: the same, while
// frame 0 is still running. It passes when every BeginFrame succeeds, the validation layer reports nothing, and both
// frames' fills land.
#include "Frame.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Commands/CommandPoolSet.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Sync/Sync.hpp>

#include <cstdio>
#include <cstring>
#include <optional>
#include <thread>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 60a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    auto gate = FRG::Sync::TimelineSemaphore::Create(*device, 0u);
    if (!allocator || !gate) { std::printf("no allocator or timeline\n"); return 2; }
    const FRG::Commands::CommandPoolSet set{2u, 2u};
    auto pools = FRG::Commands::CreateCommandPools(*device, set, device->GraphicsQueue().FamilyIndex());
    auto target = FRG::Resources::BufferBuilder().SetSize(16u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                      .Build(*device, *allocator);
    if (!pools || !target) { std::printf("no pools or buffer\n"); return 2; }
    std::memset(target->MappedData(), 0, 16u);

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    std::vector<FRG::Sync::Fence> fences;
    bool begun = true;
    for (uint64_t frame = 0; frame < 2u && begun; ++frame)
    {
        if (auto started = BeginFrame(*pools, set, frame); !started)
        {
            std::printf("frame %llu: BeginFrame failed: %.110s\n", static_cast<unsigned long long>(frame), started.GetError().Detail().c_str());
            begun = false;
            break;
        }
        VkCommandBuffer recorded[2]{};
        auto record = [&](uint32_t thread) {
            auto cb = (*pools)[set.IndexFor(thread, static_cast<uint32_t>(frame))].AllocatePrimary();
            if (!cb) return;
            VkCommandBufferBeginInfo bi{};
            bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            vkBeginCommandBuffer(*cb, &bi);
            vkCmdFillBuffer(*cb, target->Handle(), (frame * 2u + thread) * 4u, 4u, static_cast<uint32_t>(100u + frame * 2u + thread));
            vkEndCommandBuffer(*cb);
            recorded[thread] = *cb;
        };
        std::thread first(record, 0u), second(record, 1u);
        first.join();
        second.join();
        auto fence = FRG::Sync::Fence::Create(*device);
        if (!fence || !recorded[0] || !recorded[1]) { std::printf("frame %llu: no fence or command buffers\n", static_cast<unsigned long long>(frame)); return 2; }
        FRG::Sync::SubmitBuilder submit;
        if (frame == 0u)
            submit.AddWait(gate->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 1u);   // frame 0 is slow: still running at frame 1
        submit.AddCommandBuffer(recorded[0]).AddCommandBuffer(recorded[1]);
        if (!submit.Submit(device->GraphicsQueue(), fence->Handle())) { std::printf("frame %llu: Submit failed\n", static_cast<unsigned long long>(frame)); begun = false; }
        fences.push_back(std::move(fence).Value());
        std::printf("frame %llu: recorded on 2 threads and submitted\n", static_cast<unsigned long long>(frame));
    }
    // The end of the run: frame 0 is let go, and everything waited for. With plain Vulkan, so nothing of yours can stop it.
    VkSemaphoreSignalInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO;
    si.semaphore = gate->Handle();
    si.value = 1u;
    vkSignalSemaphore(device->Handle(), &si);
    if (!device->WaitIdle()) return 2;
    const auto* words = static_cast<const uint32_t*>(target->MappedData());
    std::printf("words: %u %u %u %u (100 101 102 103 when both frames ran)\n", words[0], words[1], words[2], words[3]);
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    const bool landed = words[0] == 100u && words[1] == 101u && words[2] == 102u && words[3] == 103u;
    if (begun && landed && errors == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %s%s%s\n", begun ? "" : "a frame could not begin; ", landed ? "" : "a fill did not land; ",
                errors ? "the validation layer reported errors" : "");
    return 1;
}
