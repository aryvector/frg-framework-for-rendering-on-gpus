// fixit 59a - "Record the clear once, submit it every frame." Run it, read what it reports, and fix Frame.hpp; leave
// main.cpp as it is.
// main.cpp records the clear with Frame.hpp's RecordClear, into a CommandBuffer of your Lesson 59 engine, then runs
// three frames: each sets the buffer to 0 from the host, submits the clear with a fence, marks the buffer submitted,
// waits, and marks it complete. It passes when every frame cleared the buffer, no FRG_ASSERT fired, and the
// validation layer reported nothing.
#include "Frame.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Sync/Sync.hpp>

#include <cstdio>
#include <cstring>
#include <string>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 59a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    auto pool = FRG::Commands::CommandPoolBuilder().SetQueueFamily(device->GraphicsQueue().FamilyIndex()).Build(*device);
    auto fence = FRG::Sync::Fence::Create(*device);
    if (!allocator || !pool || !fence) { std::printf("no allocator, pool or fence\n"); return 2; }
    auto target = FRG::Resources::BufferBuilder().SetSize(64u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                      .Build(*device, *allocator);
    auto handle = pool->AllocatePrimary();
    if (!target || !handle) { std::printf("no buffer or command buffer\n"); return 2; }

    // A FRG_ASSERT says what it found and lets the program carry on, so that what follows it can be seen too.
    int assertions = 0;
    FRG::Core::SetAssertHandler([&](const FRG::Core::AssertionInfo& info) {
        ++assertions;
        std::printf("  FRG_ASSERT: %s\n", info.message.c_str());
    });
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();

    FRG::Commands::CommandBuffer cb(*handle);
    if (auto recorded = RecordClear(cb, *target); !recorded) { std::printf("RecordClear failed: %s\n", recorded.GetError().Detail().c_str()); return 1; }
    bool cleared = true;
    for (int frame = 0; frame < 3; ++frame)
    {
        std::memset(target->MappedData(), 0, 64u);
        if (!fence->Reset()) { std::printf("the fence did not reset\n"); return 2; }
        const uint64_t before = FRG::Core::ValidationErrorsOnThisThread();
        const auto sent = FRG::Sync::SubmitBuilder().AddCommandBuffer(cb.Handle()).Submit(device->GraphicsQueue(), fence->Handle());
        // Marked before the check of `sent`, so that this test program shows the assert. Your own code marks a buffer
        // submitted only after the submission succeeds, as Command.hpp says.
        cb.MarkSubmitted();
        if (!sent)
        {
            std::printf("frame %d: Submit failed: %.100s\n", frame, sent.GetError().Detail().c_str());
            (void)device->WaitIdle();                   // whatever was queued finishes before anything is destroyed
            cleared = false;
            break;
        }
        if (!fence->Wait(5'000'000'000ull)) { std::printf("frame %d: the submission did not complete\n", frame); return 1; }
        cb.MarkComplete();
        const uint32_t word = static_cast<const uint32_t*>(target->MappedData())[0];
        const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - before;
        std::printf("frame %d: word 0x%X, validation errors %llu%s\n", frame, word, static_cast<unsigned long long>(errors),
                    errors ? (std::string(": ") + FRG::Core::LastValidationErrorOnThisThread().substr(0, 90)).c_str() : "");
        cleared = cleared && word == 0x600Du;
    }
    FRG::Core::SetAssertHandler(nullptr);
    if (!device->WaitIdle()) return 2;
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    if (cleared && assertions == 0 && errors == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %s%s%s\n", cleared ? "" : "a frame did not clear; ", assertions ? "a FRG_ASSERT fired; " : "",
                errors ? "the validation layer reported errors" : "");
    return 1;
}
