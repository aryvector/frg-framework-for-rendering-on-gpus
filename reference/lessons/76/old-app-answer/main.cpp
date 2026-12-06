//@@ step 7
// Reference app — Lesson 76, residency and streaming. Follows apps/lesson76/README.md against the engine's API: a sparse
// 256 x 256 texture of 9 levels, only levels 2 to 8 bound and filled, each a colour of its own; a 16 x 2 storage image
// written by shader.comp: row 0 the texture at level x / 2, clamped to what is bound; row 1 the feedback.
#include <Core/Arguments.hpp>
//@@ step 8
#include <Resources/Buffer.hpp>
//@@ step 7
#include <Commands/Command.hpp>
//@@ step 8
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
//@@ step 7
#include <Devices/Device.hpp>
//@@ step 8
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
//@@ step 7
#include <GpuMemory/Sparse.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
//@@ step 8
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "../common/WritePng.hpp"
//@@ step 7

#include <cstdlib>
#include <algorithm>
#include <filesystem>
//@@ step 8
#include <span>
//@@ step 7
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson76)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

constexpr uint32_t kSide = 256, kLevels = 9, kFirstBound = 2;

//@@ step 8
// Level k's colour, as RGBA8 bytes: red 20 + 25k, green 200, blue 100 - 10k.
uint32_t LevelColour(uint32_t k) { return (20u + 25u * k) | 200u << 8 | (100u - 10u * k) << 16 | 255u << 24; }
//@@ step 7
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson76", "Residency and streaming")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 16, H = 2;

    // Sparse images, and the residency the shader asks about: three features, chained in.
    static VkPhysicalDeviceFeatures2 sparse{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    sparse.features.sparseBinding = VK_TRUE;
    sparse.features.sparseResidencyImage2D = VK_TRUE;
    sparse.features.shaderResourceResidency = VK_TRUE;
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson76").SetValidation(true).Build(), "Creating the instance");
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&sparse).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");
    const VkDevice d = device.Handle();

    // The streamed texture: a sparse image, made by hand (Image::Create binds memory to the whole image).
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = VK_FORMAT_R8G8B8A8_UNORM;
    ci.extent = {kSide, kSide, 1};
    ci.mipLevels = kLevels;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VkImage texture = VK_NULL_HANDLE;
    if (vkCreateImage(d, &ci, nullptr, &texture) != VK_SUCCESS) Fail("Creating the sparse texture failed");
    const auto layout = Take(FRG::GpuMemory::QuerySparseLayout(device, texture, {kSide, kSide}, kLevels), "Asking the texture's tiles");

    // The streamer has bound levels 2 to 8; levels 0 and 1 have no memory. A level above the mip tail is bound tile by
    // tile, a page each; the levels in the tail, if this GPU has one, are bound as a whole (Lesson 73). The course's
    // GPU has no tail; an AMD Radeon RX 9070 XT puts levels 2 to 8 of this texture in it.
    const uint32_t firstTail = layout.mipTailBytes > 0 ? std::min(layout.mipTailFirstLevel, kLevels) : kLevels;
    if (firstTail < kFirstBound) Fail("This GPU's mip tail holds level 0 or 1, which this app leaves unbound");
    std::vector<FRG::GpuMemory::TileCoord> tiles;
    for (uint32_t level = kFirstBound; level < firstTail; ++level)
    {
        const VkExtent2D n = FRG::GpuMemory::TilesInLevel(layout, level);
        for (uint32_t y = 0; y < n.height; ++y)
            for (uint32_t x = 0; x < n.width; ++x) tiles.push_back({x, y, level});
    }
    uint32_t type = 0;
    while (type < 32 && !((layout.memoryTypeBits >> type) & 1u)) ++type;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = tiles.size() * layout.pageBytes + (firstTail < kLevels ? layout.mipTailBytes : 0);
    ai.memoryTypeIndex = type;
    VkDeviceMemory pages = VK_NULL_HANDLE;
    if (vkAllocateMemory(d, &ai, nullptr, &pages) != VK_SUCCESS) Fail("Allocating the pages failed");
    std::vector<FRG::GpuMemory::TileBinding> plan;
    std::vector<VkSparseImageMemoryBind> binds;
    for (size_t i = 0; i < tiles.size(); ++i)
    {
        const VkDeviceSize at = i * layout.pageBytes;
        plan.push_back({tiles[i], at});
        binds.push_back(FRG::GpuMemory::MakeTileBind(layout, tiles[i], pages, at));
    }
    for (const std::string& problem : FRG::GpuMemory::ValidateTileBindings(layout, plan, ai.allocationSize, false)) Fail(problem.c_str());
    std::vector<VkSparseMemoryBind> tail;
    if (firstTail < kLevels) tail.push_back(FRG::GpuMemory::MakeMipTailBind(layout, pages, tiles.size() * layout.pageBytes));
    if (!FRG::GpuMemory::BindSparse(device, texture, binds, tail)) Fail("Binding the pages failed");

//@@ step 8
    // Each bound level filled with its colour, through one staging buffer.
    VkDeviceSize bytes = 0;
    for (uint32_t level = kFirstBound; level < kLevels; ++level) bytes += VkDeviceSize(std::max(kSide >> level, 1u)) * std::max(kSide >> level, 1u) * 4;
    auto staging = Take(FRG::Resources::BufferBuilder().SetSize(bytes).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                            .Build(device, allocator), "Creating the staging buffer");
    std::vector<VkBufferImageCopy> copies;
    std::vector<uint32_t> texels;
    for (uint32_t level = kFirstBound; level < kLevels; ++level)
    {
        const uint32_t side = std::max(kSide >> level, 1u);
        VkBufferImageCopy c{};
        c.bufferOffset = texels.size() * 4;
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1};
        c.imageExtent = {side, side, 1};
        copies.push_back(c);
        texels.insert(texels.end(), size_t(side) * side, LevelColour(level));
    }
    if (!staging.Write(std::as_bytes(std::span(texels))) || !staging.Flush()) Fail("Writing the staging buffer failed");
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = texture;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = VK_FORMAT_R8G8B8A8_UNORM;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, kLevels, 0, 1};
    VkImageView view = VK_NULL_HANDLE;
    if (vkCreateImageView(d, &vi, nullptr, &view) != VK_SUCCESS) Fail("Creating the texture's view failed");
    // One level at a time, the nearest: Lesson 76 measured the residency code blending two levels say "not resident"
    // at whole levels with both bound.
    auto sampler = Take(FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Nearest).SetMipmapMode(FRG::Resources::MipmapMode::Nearest)
                            .SetLodRange(0.0f, float(kLevels)).Build(device), "Creating the sampler");

    // The picture the shader writes, and a buffer to read it back into.
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator), "Creating the image");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");

    // The picture at binding 0, the texture at binding 1.
    auto setLayout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                              .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device), "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(setLayout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter().WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(1, view, sampler.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER).Update(device, set);

    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(setLayout)
                             .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(float)).Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W, 1, 1}, local);   // one invocation for each column
    const float firstResident = 2.25f;   // the clamp: a little above kFirstBound, the sharpest level with every level after it bound

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, texture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyBufferToImage(cb, staging.Handle(), texture, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(copies.size()), copies.data());
        FRG::Resources::TransitionImage(cb, texture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(firstResident), &firstResident);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Running the dispatch failed");
    if (!readback.Invalidate()) Fail("Reading the image back failed");

    const auto* bytesOut = static_cast<const uint8_t*>(readback.MappedData());
    const std::vector<uint8_t> pixels(bytesOut, bytesOut + size_t(W) * H * 4);
//@@ step 7
    vkDeviceWaitIdle(d);
//@@ step 8
    vkDestroyImageView(d, view, nullptr);
//@@ step 7
    vkDestroyImage(d, texture, nullptr);
    vkFreeMemory(d, pages, nullptr);
//@@ step 8
    if (!frgapp::WritePng(out, pixels, W, H)) Fail("Could not write the image");
//@@ step 7
    return 0;
}
//@@ end
