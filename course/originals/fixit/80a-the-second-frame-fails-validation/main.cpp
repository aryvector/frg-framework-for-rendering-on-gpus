// fixit 80a - "Two passes, three frames." Run it, read what it reports, and fix Profiler.hpp; leave main.cpp as it is.
// main.cpp makes, with your engine, a device and your GpuTimer of two regions. Each of three frames is one command
// buffer: the profiler's BeginFrame, then two passes, each a vkCmdFillBuffer between the profiler's BeginPass and EndPass:
// 1 MiB, then 4 MiB. After each frame has run it reads the timer. It passes when every frame has a time for both
// passes and the validation layer said nothing.
#include "Profiler.hpp"

#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Profiling/Timestamps.hpp>

#include <cstdio>
#include <string>

int main()
{
    FRG::Core::Log::SetLevel(FRG::Core::LogLevel::Warning);   // the engine's progress lines left out; its errors stay
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit80a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); return 2; }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    if (!allocator) { std::printf("no allocator\n"); return 2; }
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, pd);
    if (!pool) { std::printf("no command pool\n"); return 2; }
    auto target = FRG::Resources::BufferBuilder().SetSize(4u << 20).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                      .SetMemory(FRG::GpuMemory::MemoryUsage::DeviceLocal).Build(*device, *allocator);
    if (!target) { std::printf("no buffer\n"); return 2; }
    auto props = FRG::Profiling::QueryTimestampProperties(device->PhysicalHandle(), device->GraphicsQueue().FamilyIndex());
    if (!props) { std::printf("this GPU cannot run the fixit: %s\n", props.GetError().Detail().c_str()); return 2; }
    auto timer = FRG::Profiling::GpuTimer::Create(*device, 2u, *props);
    if (!timer) { std::printf("GpuTimer::Create: %s\n", timer.GetError().Detail().c_str()); return 1; }
    const Profiler profiler(*timer);

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    uint32_t missing = 0u;
    for (uint64_t frame = 0; frame < 3u; ++frame)
    {
        const auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
            profiler.BeginFrame(cb, frame);
            profiler.BeginPass(cb, 0u);
            vkCmdFillBuffer(cb, target->Handle(), 0u, 1u << 20, 1u);
            profiler.EndPass(cb, 0u);
            profiler.BeginPass(cb, 1u);
            vkCmdFillBuffer(cb, target->Handle(), 0u, 4u << 20, 2u);
            profiler.EndPass(cb, 1u);
        });
        if (!ran)
        {
            std::printf("frame %llu: ImmediateSubmit: %s\nFAIL: the frame failed validation\n", (unsigned long long)frame,
                        ran.GetError().Detail().c_str());
            return 1;
        }
        auto times = timer->Read();
        if (!times) { std::printf("frame %llu: Read: %s\n", (unsigned long long)frame, times.GetError().Detail().c_str()); return 1; }
        std::string line = "frame " + std::to_string(frame) + ":";
        for (uint32_t pass = 0; pass < 2u; ++pass)
        {
            const auto& t = (*times)[pass];
            char b[64];
            if (t) std::snprintf(b, sizeof(b), " pass %u %.3f ms;", pass, *t / 1.0e6);
            else std::snprintf(b, sizeof(b), " pass %u no time;", pass);
            line += b;
            missing += t ? 0u : 1u;
        }
        std::printf("%s\n", line.c_str());
        std::fflush(stdout);   // before the layer's messages, which are not buffered
    }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    if (missing == 0u && errors == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (missing) why += std::to_string(missing) + " passes without a time";
    if (errors) why += std::string(why.empty() ? "" : "; ") + "the validation layer reported errors";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
