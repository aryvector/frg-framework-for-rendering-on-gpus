// fixit 67a - "A deferred render pass: the albedo, then the lighting." Run it, read what it reports, and fix
// Deferred.hpp; leave main.cpp as it is.
// main.cpp makes the colleague's render pass with your Lesson 67 RenderPass::Create, two 16 x 16 images and a
// framebuffer, runs both subpasses (they clear: no draws), then copies the lit picture's pixel (8, 8) out. The lit
// picture is cleared blue. The validation layer runs with its synchronization checks. It passes when the render pass is
// made, the layer reports nothing, and the pixel is blue.
#include "Deferred.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>

#include <cstdio>
#include <string>
#include <vector>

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
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 67a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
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

    auto pass = FRG::FrameGraph::RenderPass::Create(*device, deferred::Pass());
    if (!pass) {
        std::printf("RenderPass::Create refused it: %s\nFAIL: the render pass was not made\n", pass.GetError().Detail().c_str());
        return 1;
    }
    std::vector<FRG::Resources::Image> images;
    for (int k = 0; k < 2; ++k) {
        auto i = FRG::Resources::ImageBuilder().SetExtent(16u, 16u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                     .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                     .Build(*device, *allocator);
        if (!i) { std::printf("no image\n"); return 2; }
        images.push_back(std::move(i).Value());
    }
    const VkImageView views[2]{images[0].View(), images[1].View()};
    auto framebuffer = FRG::FrameGraph::Framebuffer::Create(*device, *pass, views, VkExtent2D{16u, 16u});
    auto out = FRG::Resources::BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                   .Build(*device, *allocator);
    if (!framebuffer || !out) { std::printf("no framebuffer or buffer\n"); return 2; }

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        VkClearValue clears[2]{};
        clears[0].color.float32[0] = 1.0f;                               // the albedo red
        clears[0].color.float32[3] = 1.0f;
        clears[1].color.float32[2] = 1.0f;                               // the lit picture blue
        clears[1].color.float32[3] = 1.0f;
        VkRenderPassBeginInfo bi{};
        bi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        bi.renderPass = pass->Handle();
        bi.framebuffer = framebuffer->Handle();
        bi.renderArea = {{0, 0}, {16u, 16u}};
        bi.clearValueCount = 2u;
        bi.pClearValues = clears;
        VkSubpassBeginInfo sbi{};
        sbi.sType = VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO;
        sbi.contents = VK_SUBPASS_CONTENTS_INLINE;
        VkSubpassEndInfo sei{};
        sei.sType = VK_STRUCTURE_TYPE_SUBPASS_END_INFO;
        vkCmdBeginRenderPass2(cb, &bi, &sbi);
        for (uint32_t s = 1; s < pass->SubpassCount(); ++s)
            vkCmdNextSubpass2(cb, &sbi, &sei);
        vkCmdEndRenderPass2(cb, &sei);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageOffset = {8, 8, 0};
        copy.imageExtent = {1u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, images[1].Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out->Handle(), 1u, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) { std::printf("the commands did not run: %.100s\n", ran.GetError().Detail().c_str()); (void)device->WaitIdle(); }
    const uint32_t pixel = *static_cast<const uint32_t*>(out->MappedData());
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    std::printf("the lit picture at (8, 8): rgba(%u, %u, %u, %u); validation errors: %llu\n", pixel & 255u, (pixel >> 8) & 255u,
                (pixel >> 16) & 255u, pixel >> 24, static_cast<unsigned long long>(errors));
    if (ran && errors == 0u && pixel == 0xFFFF0000u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (errors) why += "the validation layer reported errors";
    if (pixel != 0xFFFF0000u) why += std::string(why.empty() ? "" : "; ") + "the pixel is not blue";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
