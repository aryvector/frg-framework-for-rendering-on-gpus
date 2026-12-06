// fixit 61a - "The pass draws into an offscreen target, with its draws recorded as a secondary." Run it, read what it
// reports, and fix Pass.hpp; leave main.cpp as it is.
// main.cpp renders into a 64 x 64 R8G8B8A8_UNORM image with your Lesson 61 engine: a secondary, begun with
// BeginSecondary and what Pass.hpp's PassAttachments says, clears it green; the primary runs it inside its rendering.
// Before running it, your ValidateSecondaryInRendering compares the two. It passes when that check finds nothing, the
// validation layer reports nothing, and the picture is green.
#include "Pass.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Commands/Secondary.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int main()
{
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 61a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).Build();
    if (!instance) {
        std::printf("no instance: this fixit needs the validation layer (docs/WINDOWS-SETUP)\n");
        return 2;
    }
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device\n"); return 2; }
    auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
    auto pool = FRG::Commands::CommandPoolBuilder().SetQueueFamily(device->GraphicsQueue().FamilyIndex()).Build(*device);
    if (!allocator || !pool) { std::printf("no allocator or pool\n"); return 2; }
    const VkFormat targetFormat = VK_FORMAT_R8G8B8A8_UNORM;
    auto target = FRG::Resources::ImageBuilder().SetExtent(64u, 64u).SetFormat(targetFormat)
                      .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator);
    auto row = FRG::Resources::BufferBuilder().SetSize(256u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                   .Build(*device, *allocator);
    auto handle = pool->AllocateSecondary(1u);
    if (!target || !row || !handle) { std::printf("no image, buffer or secondary\n"); return 2; }

    FRG::Commands::InheritedRendering primary;                                     // what the primary's rendering really has
    primary.colorFormats = {targetFormat};
    const FRG::Commands::InheritedRendering told = PassAttachments(targetFormat);
    const std::vector<std::string> problems =
        FRG::Commands::ValidateSecondaryInRendering(VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT, primary, told);
    for (const std::string& p : problems) std::printf("ValidateSecondaryInRendering: %s\n", p.c_str());

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    FRG::Commands::CommandBuffer secondary(handle->front());
    if (auto begun = FRG::Commands::BeginSecondary(secondary, &told); !begun) { std::printf("BeginSecondary failed: %s\n", begun.GetError().Detail().c_str()); return 1; }
    VkClearAttachment clear{};
    clear.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    clear.clearValue.color.float32[1] = 1.0f;
    clear.clearValue.color.float32[3] = 1.0f;
    const VkClearRect rect{{{0, 0}, {64u, 64u}}, 0u, 1u};
    vkCmdClearAttachments(secondary.Handle(), 1u, &clear, 1u, &rect);
    if (!secondary.End()) { std::printf("End failed\n"); return 1; }
    const VkCommandBuffer secondaries[1]{secondary.Handle()};

    auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, target->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo color{};
        color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        color.imageView = target->View();
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        ri.flags = VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
        ri.renderArea = {{0, 0}, {64u, 64u}};
        ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachments = &color;
        vkCmdBeginRendering(cb, &ri);
        (void)FRG::Commands::ExecuteSecondaries(cb, secondaries);
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, target->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {64u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, target->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, row->Handle(), 1u, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran) { std::printf("the frame did not run: %.100s\n", ran.GetError().Detail().c_str()); (void)device->WaitIdle(); }
    const uint32_t pixel = static_cast<const uint32_t*>(row->MappedData())[0];
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    std::printf("pixel (0, 0): rgba(%u, %u, %u, %u); validation errors: %llu\n", pixel & 255u, (pixel >> 8) & 255u, (pixel >> 16) & 255u,
                pixel >> 24, static_cast<unsigned long long>(errors));
    if (problems.empty() && errors == 0u && pixel == 0xFF00FF00u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (!problems.empty()) why += "ValidateSecondaryInRendering found a mismatch";
    if (errors) why += std::string(why.empty() ? "" : "; ") + "the validation layer reported errors";
    if (pixel != 0xFF00FF00u) why += std::string(why.empty() ? "" : "; ") + "the picture is not green";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
