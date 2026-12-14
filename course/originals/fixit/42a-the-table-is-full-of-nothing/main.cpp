// fixit 42a - "A removed texture's slot is free again for the one that replaces it, so the table holds what is live."
// Run it, read what it reports, and fix TextureTable.hpp; leave main.cpp as it is.
// main.cpp keeps 4 textures live in the colleague's table, with 2 frames in flight, and for 8 frames replaces one of
// them every frame: Remove the oldest, Add the new one, EndFrame. It passes when every Add succeeds, 4 textures are in
// the table at the end, and the layer reports nothing.
#include "TextureTable.hpp"
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Sampler.hpp>
#include <cstdio>
#include <deque>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 42a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) { std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n"); return 2; }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetDescriptorIndexing(true).Build(*instance);
    if (!device) { std::printf("no device with descriptor indexing\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    if (!allocator) { std::printf("no allocator\n"); return 2; }
    auto image = FRG::Resources::ImageBuilder().SetExtent(1u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT)
                     .Build(*device, *allocator);
    auto sampler = FRG::Resources::SamplerBuilder().Build(*device);
    if (!image || !sampler) { std::printf("no image or sampler\n"); return 2; }

    constexpr uint32_t kLive = 4u, kReplacedPerFrame = 1u, kFramesInFlight = 2u, kFrames = 8u;
    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto table = MakeTextureTable(*device, kLive, kReplacedPerFrame, kFramesInFlight);
    if (!table) { std::printf("no table\n"); return 2; }
    std::printf("the table: %u slots\n", table->Capacity());
    std::deque<uint32_t> live;                                      // the textures in the table, oldest first
    for (uint32_t t = 0; t < kLive; ++t) {
        auto index = table->Add(image->View(), sampler->Handle());
        if (!index) { std::printf("texture %u: no slot\n", t); return 1; }
        live.push_back(*index);
    }
    bool everyAdd = true;
    for (uint32_t k = 0; k < kFrames && everyAdd; ++k) {
        if (!table->Remove(live.front())) { std::printf("frame %u: the oldest texture was not in the table\n", k); return 1; }
        live.pop_front();
        auto index = table->Add(image->View(), sampler->Handle());  // its replacement
        if (!index) {
            std::printf("frame %u: no slot for the new texture: %u in the table, %u removed and waiting\n", k,
                        table->Used(), table->Pending());
            everyAdd = false;
            break;
        }
        live.push_back(*index);
        std::printf("frame %u: the new texture got slot %u (%u in the table, %u waiting)\n", k, *index, table->Used(),
                    table->Pending());
        table->EndFrame();
    }
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    std::printf("\nevery Add succeeded: %s; textures in the table: %u\n", everyAdd ? "yes" : "no", table->Used());
    std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = everyAdd && table->Used() == kLive && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
