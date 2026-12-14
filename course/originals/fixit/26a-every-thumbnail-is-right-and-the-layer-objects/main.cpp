// fixit 26a - "The thumbnails come out right on every machine, so the barriers must be right." Run it, read what it
// reports, and fix ThumbnailBake.hpp; leave main.cpp as it is.
// main.cpp bakes one 64 x 64 texture with the colleague's RecordBake, on your Lesson 26 engine, with the validation
// layer's synchronization validation on: it checks every barrier against the commands on either side of it.
#include "ThumbnailBake.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace
{
// The engine's log as the console shows it, but without the time and the file and line each record came from: those
// differ from run to run, and from your engine's files to the course's, so this way your run reads like the page's.
class PlainSink final : public FRG::Core::LogSink
{
public:
    void Write(const FRG::Core::LogRecord& r) override
    {
        std::printf("%-9s%-18s%s\n", std::string(FRG::Core::NameOf(r.level)).c_str(), r.category.c_str(), r.message.c_str());
    }
};
} // namespace

int main()
{
    FRG::Core::Log::AddSink(std::make_shared<PlainSink>());
    VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    VkValidationFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    features.enabledValidationFeatureCount = 1u;
    features.pEnabledValidationFeatures = &sync;
    // Layer 1.4.357 checks a shader's reads and writes for hazards only with this setting on.
    static const VkBool32 kOn = VK_TRUE;
    static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                   VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
    VkLayerSettingsCreateInfoEXT settings{};
    settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    settings.settingCount = 1u;
    settings.pSettings = &kShaderAccesses;
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 26a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features)
                        .AddExtensionStruct(&settings).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    FRG::Commands::CommandPoolDesc poolDesc;
    poolDesc.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, poolDesc);
    if (!allocator || !pool) { std::printf("no allocator or pool\n"); return 2; }

    constexpr uint32_t kSize = 64u;
    constexpr VkDeviceSize kBytes = VkDeviceSize{kSize} * kSize * 4u;
    auto staging = FRG::Resources::BufferBuilder().SetSize(kBytes).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                       .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).SetDebugName("staging").Build(*device, *allocator);
    auto readback = FRG::Resources::BufferBuilder().SetSize(kBytes).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                        .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName("readback").Build(*device, *allocator);
    auto image = FRG::Resources::ImageBuilder().SetExtent(kSize, kSize).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                     .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                     .SetDebugName("texture").Build(*device, *allocator);
    if (!staging || !readback || !image) { std::printf("no buffers or image\n"); return 2; }

    std::vector<uint32_t> pixels(kSize * kSize);
    for (uint32_t i = 0; i < pixels.size(); ++i) pixels[i] = 0xFF000000u | (i * 2654435761u >> 8);   // every pixel different
    std::memcpy(staging->MappedData(), pixels.data(), kBytes);
    if (!staging->Flush()) { std::printf("flush failed\n"); return 1; }   // the CPU's writes, for the GPU (Lesson 16)

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        RecordBake(cb, staging->Handle(), image->Handle(), readback->Handle(), kSize, kSize);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);   // for the CPU's read
    });
    if (!ran) { std::printf("the bake did not run\n"); return 1; }
    if (!readback->Invalidate()) { std::printf("invalidate failed\n"); return 1; }   // the GPU's writes, for the CPU (Lesson 16)
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;

    uint32_t same = 0;
    for (uint32_t i = 0; i < pixels.size(); ++i)
        same += std::memcmp(static_cast<const uint32_t*>(readback->MappedData()) + i, &pixels[i], 4u) == 0 ? 1u : 0u;
    std::printf("\nthumbnail: %u of %u pixels as uploaded\n", same, kSize * kSize);
    std::printf("validation errors during the bake: %llu\n", static_cast<unsigned long long>(errors));
    const bool ok = same == kSize * kSize && errors == 0u;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
