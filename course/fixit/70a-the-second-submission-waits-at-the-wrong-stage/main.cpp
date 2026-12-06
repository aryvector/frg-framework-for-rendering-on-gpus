// fixit 70a - "Two submissions: the first writes A, the second reads it." Run it, read what it reports, and fix
// Handover.hpp; leave main.cpp as it is.
// main.cpp runs Lesson 70's two submissions with your engine: the first writes A, at x a grey of 4x + 3, and signals a
// timeline semaphore at the colleague's signal stage; the second waits for it at their wait stage, writes B, at x what A
// holds at x + 1, and copies B out. The validation layer runs with its synchronization checks. It passes when both
// submissions are accepted, the layer reports nothing, and every column of B is right.
#include "Handover.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <FrameGraph/RenderGraph.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Sync/Sync.hpp>

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace
{
const char* kFirst = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D a;
void main() { const int x = int(gl_LocalInvocationID.x); imageStore(a, ivec2(x, 0), vec4(vec3(float(4 * x + 3) / 255.0), 1.0)); }
)";
const char* kSecond = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform readonly image2D a;
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D b;
void main() { const int x = int(gl_LocalInvocationID.x); imageStore(b, ivec2(x, 0), imageLoad(a, ivec2((x + 1) % 64, 0))); }
)";

void Record(VkCommandBuffer cb, VkImage image, const FRG::FrameGraph::Barrier& b)
{
    VkImageMemoryBarrier2 m{};
    m.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    m.srcStageMask = b.srcStage;
    m.srcAccessMask = b.srcAccess;
    m.dstStageMask = b.dstStage;
    m.dstAccessMask = b.dstAccess;
    m.oldLayout = b.oldLayout;
    m.newLayout = b.newLayout;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image;
    m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkDependencyInfo d{};
    d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cb, &d);
}
} // namespace

int main()
{
    static VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    VkValidationFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    features.enabledValidationFeatureCount = 1u;
    features.pEnabledValidationFeatures = &sync;
    // Layer 1.4.357 checks a shader's reads and writes for hazards only with this setting on; 1.3.275 always checks them.
    static const VkBool32 kOn = VK_TRUE;
    static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                   VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
    VkLayerSettingsCreateInfoEXT settings{};
    settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    settings.settingCount = 1u;
    settings.pSettings = &kShaderAccesses;
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 70a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features)
                        .AddExtensionStruct(&settings).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetTimelineSemaphores(true).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    auto pool = FRG::Commands::CommandPoolBuilder().SetQueueFamily(device->GraphicsQueue().FamilyIndex()).Build(*device);
    if (!allocator || !pool) { std::printf("no allocator or pool\n"); return 2; }
    std::vector<FRG::Resources::Image> images;
    for (int k = 0; k < 2; ++k) {
        auto i = FRG::Resources::ImageBuilder().SetExtent(64u, 1u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                     .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator);
        if (!i) { std::printf("no image\n"); return 2; }
        images.push_back(std::move(i).Value());
    }
    auto out = FRG::Resources::BufferBuilder().SetSize(256u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                   .Build(*device, *allocator);
    auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                      .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT).Build(*device);
    auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2).Build(*device);
    if (!out || !layout || !sets) { std::printf("no buffer, set layout or allocator\n"); return 2; }
    auto set = sets->Allocate(*layout);
    if (!set) { std::printf("no set\n"); return 2; }
    FRG::Descriptors::DescriptorWriter().WriteImage(0, images[0].View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(1, images[1].View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE).Update(*device, *set);
    auto firstCode = FRG::Shaders::CompileGlsl(kFirst, FRG::Shaders::ShaderStage::Compute, "first.comp");
    auto secondCode = FRG::Shaders::CompileGlsl(kSecond, FRG::Shaders::ShaderStage::Compute, "second.comp");
    if (!firstCode || !secondCode) { std::printf("the shaders did not compile\n"); return 2; }
    auto first = FRG::Pipelines::ComputePipelineBuilder().SetShader(*firstCode).AddDescriptorSetLayout(*layout).Build(*device);
    auto second = FRG::Pipelines::ComputePipelineBuilder().SetShader(*secondCode).AddDescriptorSetLayout(*layout).Build(*device);
    if (!first || !second) { std::printf("no pipelines\n"); return 2; }

    auto handles = pool->AllocatePrimary(2);
    auto timeline = FRG::Sync::TimelineSemaphore::Create(*device, 0);
    if (!handles || !timeline) { std::printf("no command buffers or semaphore\n"); return 2; }
    FRG::Commands::CommandBuffer firstHalf((*handles)[0]), secondHalf((*handles)[1]);
    if (!firstHalf.Begin() || !secondHalf.Begin()) { std::printf("the command buffers did not begin\n"); return 2; }
    for (const FRG::Resources::Image& image : images)
        Record(firstHalf.Handle(), image.Handle(), FRG::FrameGraph::Barrier{VK_PIPELINE_STAGE_2_NONE, 0u, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                                                VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL});
    vkCmdBindDescriptorSets(firstHalf.Handle(), VK_PIPELINE_BIND_POINT_COMPUTE, first->Layout(), 0, 1, &*set, 0, nullptr);
    first->Bind(firstHalf.Handle());
    vkCmdDispatch(firstHalf.Handle(), 1, 1, 1);
    vkCmdBindDescriptorSets(secondHalf.Handle(), VK_PIPELINE_BIND_POINT_COMPUTE, second->Layout(), 0, 1, &*set, 0, nullptr);
    second->Bind(secondHalf.Handle());
    vkCmdDispatch(secondHalf.Handle(), 1, 1, 1);
    Record(secondHalf.Handle(), images[1].Handle(), FRG::FrameGraph::Barrier{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                                                 VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
                                                                 VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL});
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.imageExtent = {64u, 1u, 1u};
    vkCmdCopyImageToBuffer(secondHalf.Handle(), images[1].Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out->Handle(), 1u, &copy);
    FRG::Resources::RecordHostReadBarrier(secondHalf.Handle(), VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    if (!firstHalf.End() || !secondHalf.End()) { std::printf("the command buffers did not end\n"); return 2; }

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    const bool firstOk = static_cast<bool>(FRG::Sync::SubmitBuilder().AddCommandBuffer(firstHalf.Handle())
                                               .AddSignal(timeline->Handle(), colleague::SignalStage(), 1).Submit(device->GraphicsQueue()));
    const bool secondOk = static_cast<bool>(FRG::Sync::SubmitBuilder().AddWait(timeline->Handle(), colleague::WaitStage(), 1)
                                                .AddCommandBuffer(secondHalf.Handle())
                                                .AddSignal(timeline->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 2)
                                                .Submit(device->GraphicsQueue()));
    const bool ran = firstOk && secondOk;
    if (!ran) std::printf("a submission returned an error: the first %s, the second %s\n", firstOk ? "accepted" : "returned an error", secondOk ? "accepted" : "returned an error");
    (void)device->WaitIdle();
    const auto* px = static_cast<const uint32_t*>(out->MappedData());
    uint32_t wrong = 0u;
    for (uint32_t x = 0; x < 64u; ++x)
        if ((px[x] & 255u) != 4u * ((x + 1u) % 64u) + 3u) ++wrong;
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    std::printf("B at 0: %u (7 expected); columns of B that differ: %u of 64; validation errors: %llu\n", px[0] & 255u, wrong,
                static_cast<unsigned long long>(errors));
    if (ran && errors == 0u && wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (errors) why += "the validation layer reported errors";
    if (wrong) why += std::string(why.empty() ? "" : "; ") + "B is not right";
    if (!ran) why += std::string(why.empty() ? "" : "; ") + "a submission returned an error";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
