// fixit 66a - "The shadow map, drawn, then copied out." Run it, read what it reports, and fix Shadow.hpp; leave main.cpp
// as it is.
// main.cpp makes a 16 x 16 D32_SFLOAT shadow map, renders it with a depth clear of 0.5 (a rendering that writes only
// depth), and copies pixel (8, 8) out. Both barriers come from your Lesson 66 BarrierFor and the usages Shadow.hpp
// names: UNDEFINED into the shadow pass, then the shadow pass to the copy. The validation layer runs with its
// synchronization checks. It passes when the layer reports nothing and the copy reads 0.5.
#include "Shadow.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Core/VkNames.hpp>

#include <cstdio>
#include <cstring>
#include <optional>
#include <string>

namespace
{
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
    m.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 1u, 0u, 1u};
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
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 66a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features)
                        .AddExtensionStruct(&settings).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    auto pool = FRG::Commands::CommandPoolBuilder().SetQueueFamily(device->GraphicsQueue().FamilyIndex()).Build(*device);
    if (!allocator || !pool) { std::printf("no allocator or pool\n"); return 2; }
    auto map = FRG::Resources::ImageBuilder().SetExtent(16u, 16u).SetFormat(VK_FORMAT_D32_SFLOAT)
                   .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator);
    auto out = FRG::Resources::BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                   .Build(*device, *allocator);
    if (!map || !out) { std::printf("no image or buffer\n"); return 2; }

    const FRG::FrameGraph::StageAccess drawn = FRG::FrameGraph::StageAccessFor(shadow::DrawnAs());   // into the shadow pass, from UNDEFINED:
    const FRG::FrameGraph::Barrier into{VK_PIPELINE_STAGE_2_NONE, 0u, drawn.stage, drawn.access,  // a new image, nothing before it
                            VK_IMAGE_LAYOUT_UNDEFINED, drawn.layout};
    const std::optional<FRG::FrameGraph::Barrier> toCopy = FRG::FrameGraph::BarrierFor(shadow::DrawnAs(), shadow::ReadAs());
    if (!toCopy) { std::printf("BarrierFor says no barrier is needed between the shadow pass and the copy\nFAIL\n"); return 1; }
    std::printf("into the shadow pass: %s\nfrom the shadow pass to the copy: %s to %s\n",
                std::string(FRG::Core::NameOf(into.newLayout)).c_str(), std::string(FRG::Core::NameOf(toCopy->oldLayout)).c_str(),
                std::string(FRG::Core::NameOf(toCopy->newLayout)).c_str());

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        Record(cb, map->Handle(), into);
        VkRenderingAttachmentInfo depth{};
        depth.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depth.imageView = map->View();
        depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        depth.clearValue.depthStencil = {0.5f, 0u};
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        ri.renderArea = {{0, 0}, {16u, 16u}};
        ri.layerCount = 1u;
        ri.pDepthAttachment = &depth;
        vkCmdBeginRendering(cb, &ri);
        vkCmdEndRendering(cb);
        Record(cb, map->Handle(), *toCopy);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 0u, 1u};
        copy.imageOffset = {8, 8, 0};
        copy.imageExtent = {1u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, map->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out->Handle(), 1u, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) { std::printf("the commands did not run: %.100s\n", ran.GetError().Detail().c_str()); (void)device->WaitIdle(); }
    float depthRead = 0.0f;
    std::memcpy(&depthRead, out->MappedData(), 4u);
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    std::printf("depth at (8, 8): %.3f; validation errors: %llu\n", depthRead, static_cast<unsigned long long>(errors));
    if (ran && errors == 0u && depthRead == 0.5f) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (errors) why += "the validation layer reported errors";
    if (depthRead != 0.5f) why += std::string(why.empty() ? "" : "; ") + "the copy did not read 0.5";
    if (!ran) why += std::string(why.empty() ? "" : "; ") + "the commands did not run";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
