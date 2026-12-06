// Part 2 catalogue — what the engine can do after Part 2. Compiled by tools/make_catalogues.py --check.
#include <Devices/Device.hpp>
#include <Descriptors/BindlessIndex.hpp>
#include <Descriptors/BindlessTable.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Presentation/FrameRing.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Framework/App.hpp>
#include <Resources/DepthTarget.hpp>
#include <Resources/Image.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Sampler.hpp>
#include <Presentation/Swapchain.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::Presentation;
struct Camera { float viewProjection[16]; float position[4]; };

/// @component ImageBuilder
/// @lesson 26
/// @header Resources/Image.hpp
/// @what An image and its view, described completely — 1D, 2D or 3D, mips and layers, cube maps, tiling, memory, sharing.
/// @what The view's type follows from the image unless you name one, and setting a depth format gives a depth view.
Result<void> ImageExample(const Device& device, MemoryAllocator& allocator)
{
    // [show]
    auto shadowMap = ImageBuilder()
        .SetExtent(2048u, 2048u)
        .SetFormat(VK_FORMAT_D32_SFLOAT)          // the view's aspect follows: depth
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT)
        .SetDebugName("shadow map")
        .Build(device, allocator);

    auto sky = ImageBuilder()
        .SetExtent(512u, 512u).SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT)
        .SetArrayLayers(6u)
        .AddFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)   // six layers: viewed as a cube
        .SetFullMipChain()
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT)
        .Build(device, allocator);
    // [/show]
    if (!shadowMap) return shadowMap.GetError();
    if (!sky) return sky.GetError();
    return {};
}

/// @component SamplerBuilder
/// @lesson 26
/// @header Resources/Sampler.hpp
/// @what How a texture is read: filters, mipmapping, addressing, anisotropy — on when its value is above 1 — comparison
/// @what for shadow maps, and a border colour. Unnormalised coordinates are checked against each of Vulkan's six rules.
Result<void> SamplerExample(const Device& device)
{
    // [show]
    auto shadowSampler = SamplerBuilder()
        .SetFilter(Filter::Linear)
        .SetAddressMode(AddressMode::ClampToBorder)
        .SetBorderColor(VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE)
        .SetCompare(true, VK_COMPARE_OP_LESS)        // hardware shadow filtering
        .Build(device);

    auto texture = SamplerBuilder().SetAnisotropy(8.0f).Build(device);
    // [/show]
    if (!shadowSampler) return shadowSampler.GetError();
    if (!texture) return texture.GetError();
    return {};
}

/// @component Layout transitions
/// @lesson 26
/// @header Resources/Image.hpp
/// @what What a barrier between two image layouts must wait for and make visible, worked out from the layouts — and the
/// @what mip count and aspect an image needs, from its size and format.
void TransitionExample(VkCommandBuffer cmd, VkImage image)
{
    // [show]
    const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (m.valid) {
        VkImageMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.srcAccessMask = m.srcAccess;
        barrier.dstAccessMask = m.dstAccess;
        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.image = image;
        barrier.subresourceRange = {AspectFromFormat(VK_FORMAT_R8G8B8A8_SRGB), 0u,
                                    MipLevelCount({1024u, 1024u}), 0u, 1u};
        vkCmdPipelineBarrier(cmd, m.srcStage, m.dstStage, 0u, 0u, nullptr, 0u, nullptr,
                             1u, &barrier);
    }
    // [/show]
}

/// @component Depth target
/// @lesson 26
/// @header Resources/DepthTarget.hpp
/// @what A depth image to draw into, in one call: the device's depth format, a view of the depth aspect only (so it can be
/// @what sampled too, as a shadow map), already moved into its depth-attachment layout. Given, not written.
Result<void> DepthTargetExample(const Device& device, MemoryAllocator& allocator, FRG::Commands::CommandPool& pool)
{
    // [show]
    // Sampled, as a shadow map; and copied out, to capture it as a PNG.
    const VkImageUsageFlags extra =
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    auto depth = MakeDepthTarget(device, allocator, pool, {1024u, 1024u},
                                 VK_SAMPLE_COUNT_1_BIT, extra);
    if (!depth) return depth.GetError();
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView = depth->image.View();     // the depth aspect
    attachment.imageLayout = depth->layout;         // where MakeDepthTarget left it
    // [/show]
    return Ok();
}

/// @component DescriptorSetLayoutBuilder
/// @lesson 30
/// @header Descriptors/DescriptorSetLayout.hpp
/// @what A descriptor set layout, binding by binding — with the flags a bindless array needs and samplers baked in — and
/// @what checked before Vulkan sees it: a binding used twice, a variable count not last, update-after-bind without its flag.
Result<void> LayoutExample(const Device& device)
{
    // [show]
    auto materials = DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
        .AddBinding(1u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT,
                    4096u)                            // an array of 4096 textures
        .SetBindingFlags(VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
                         VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT)
        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)
        .Build(device);
    // [/show]
    if (!materials) return materials.GetError();
    return {};
}

/// @component DescriptorAllocatorBuilder
/// @lesson 30
/// @header Descriptors/DescriptorSetLayout.hpp
/// @what Descriptor pools sized as the program needs — sets per pool, descriptors of each type per set — and a new pool
/// @what whenever the current one is full, so allocating a set never fails for want of room.
Result<VkDescriptorSet> AllocatorExample(const Device& device, const DescriptorSetLayout& layout)
{
    // [show]
    auto pools = DescriptorAllocatorBuilder()
        .SetSetsPerPool(64u)
        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u)
        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4u)
        .Build(device);
    if (!pools) return pools.GetError();
    auto set = pools->Allocate(layout);
    // [/show]
    return set;
}

/// @component DescriptorWriter
/// @lesson 31
/// @header Descriptors/DescriptorSetLayout.hpp
/// @what Fills a set: buffers, images, texel buffers and acceleration structures, into any slot of an array — a whole run
/// @what of textures is one write — applied in one call, and checkable against the layout before it is.
void WriterExample(const Device& device, VkDescriptorSet set, VkBuffer cameraBuffer,
                   VkImageView albedo, VkSampler sampler)
{
    // [show]
    DescriptorWriter writer;
    writer.WriteBuffer(0u, cameraBuffer, 0u, sizeof(Camera))
          .WriteImage(1u, albedo, sampler, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                      VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                      17u)                              // slot 17 of the array
          .Update(device, set);
    // [/show]
}

/// @component SwapchainBuilder
/// @lesson 36
/// @header Presentation/Swapchain.hpp
/// @what The swapchain, planned against what the surface offers: present modes in your order with FIFO last, a colour space
/// @what for HDR, usage beyond drawing. What the surface cannot do is named, and a minimised window is its own error to
/// @what wait out.
Result<void> SwapchainExample(const Device& device, MemoryAllocator& allocator, const Surface& surface)
{
    // [show]
    auto swapchain = SwapchainBuilder()
        .SetFormat(VK_FORMAT_B8G8R8A8_SRGB)
        .AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR)   // FIFO after it, always
        .SetImageCount(3u)
        .AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT)     // for screenshots
        .Build(device, allocator, surface);
    if (!swapchain && swapchain.GetError().Code() == ErrorCode::WindowMinimized) {
        // nothing to draw into: wait until the window has a size, then build again
    }
    // [/show]
    if (!swapchain) return swapchain.GetError();
    return {};
}

/// @component FrameRing
/// @lesson 37
/// @header Presentation/FrameRing.hpp
/// @what Frames in flight: which slot of per-frame resources a frame uses, and which earlier frame must have finished before
/// @what its slot can be reused — so the CPU records ahead without overwriting what the GPU is still reading.
uint32_t FrameRingExample(uint64_t frame)
{
    // [show]
    FrameRing ring(2u);                                // two frames in flight
    const uint32_t slot = ring.SlotFor(frame);   // this frame's command buffer, fence...
    bool mustWait = false;
    const uint64_t previous = ring.FrameToWaitFor(frame, mustWait);
    // if mustWait: wait for frame `previous` to finish before reusing `slot`
    // [/show]
    return mustWait ? static_cast<uint32_t>(previous) : slot;
}

/// @component Captures of any image
/// @lesson 37
/// @header Framework/App.hpp
/// @what Any image of a frame written as a PNG beside the frame's own capture: a shadow map, a resolved multisampled image,
/// @what a compute shader's output. Floats are clamped, depth becomes grey. The framework writes them; asking is given.
void CaptureExample(FRG::Framework::Frame& frame, const Image& shadowMap, const Image& lit)
{
    // [show]
    // In ExecuteIteration, any frame: only the captured frame keeps them.
    // Each made with TRANSFER_SRC usage, one sample: anything else is refused.
    frame.Capture(shadowMap, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, "shadow-map");
    frame.Capture(lit, VK_IMAGE_LAYOUT_GENERAL, "lit");   // <output folder>/lit.png
    // [/show]
}

/// @component BindlessIndexAllocator
/// @lesson 41
/// @header Descriptors/BindlessIndex.hpp
/// @what Slots in a bindless array: a free index when a texture arrives, and a released one kept back until the frames in
/// @what flight that might still read it have finished — so no shader reads a slot being reused.
uint32_t BindlessIndexExample()
{
    // [show]
    BindlessIndexAllocator slots(4096u, 2u);           // capacity, frames in flight
    const auto index = slots.Acquire();                // nothing if the array is full
    if (index) {
        // ... write the texture into slot *index; later, when it is unloaded:
        if (!slots.Release(*index)) {   // false: it was not in use, the caller's bug
        }                               // given out again two EndFrames from now
    }
    slots.EndFrame();
    // [/show]
    return slots.InUse();
}

/// @component BindlessTable
/// @lesson 42
/// @header Descriptors/BindlessTable.hpp
/// @what One descriptor set holding every texture the frame might sample, addressed by index from the shader: add a texture,
/// @what get its index, pass the index in a push constant or a material.
Result<uint32_t> BindlessTableExample(const Device& device, VkImageView view, VkSampler sampler)
{
    // [show]
    auto table = BindlessTable::Create(device, 4096u, 2u);   // 2 frames in flight
    if (!table) return table.GetError();
    auto index = table->Add(view, sampler);
    // in GLSL: texture(textures[nonuniformEXT(index)], uv)
    // [/show]
    return index;
}

/// @component PipelineCache
/// @lesson 47
/// @header Pipelines/Pipeline.hpp
/// @what Pipelines compiled once are loaded from a file on the next run. A cache saved by another driver, or missing, is a
/// @what warning and an empty cache — it only costs time — and the file is judged before a byte of it is trusted.
Result<void> CacheExample(const Device& device)
{
    // [show]
    auto cache = PipelineCache::FromFile(device, "pipelines.cache");
    if (!cache) return cache.GetError();
    auto pipeline = GraphicsPipelineBuilder()
        .AddShader("shaders/lit.vert").AddShader("shaders/lit.frag")
        .AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB)
        .SetCache(*cache)
        .Build(device);
    if (!pipeline) return pipeline.GetError();
    return cache->SaveToFile("pipelines.cache");   // at shutdown
    // [/show]
}
