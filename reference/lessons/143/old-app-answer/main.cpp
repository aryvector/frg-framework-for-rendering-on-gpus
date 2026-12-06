//@@ step 7
// Reference app: Lesson 143, refraction, total internal reflection and caustics. Follows apps/lesson143/README.md
// against the engine's API: Lesson 135's app without the acceleration structures, since the shader intersects its glass
// cube itself; shader.comp, one invocation a pixel of a 256 x 128 storage image, 256 paths a pixel; the dispatch
// PlanPathTracer's; the frame read back, the uniform half's pixels that are not 153 counted and logged, and the frame
// written to --out.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <PathTracing/PathTracer.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "../common/WritePng.hpp"

#include <array>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson143)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson143", "Refraction, total internal reflection and caustics")
        .AddOption("out", "Where to write the frame", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 256, H = 128;

    // A device with a compute queue: the shader traces no rays through an acceleration structure.
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson143").SetValidation(true).Build(), "Creating the instance");
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetComputeRequired(true).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::AllocatorBuilder().Build(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // The frame, the set and the pipeline, as Lesson 135's app makes them, without its binding 1: the image at binding 0 only.
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the frame");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(device, set);
    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout)
                             .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, 8).Build(device), "Building the compute pipeline");
    // The plan: 256 paths a pixel; one invocation a pixel, 32 x 16 groups of 8 x 8. The shader follows a path through at
    // most 64 surfaces, so 63 bounces: its rays at most, each a test against the cube, not a ray query.
    const FRG::PathTracing::PathTracerPlan plan = FRG::PathTracing::PlanPathTracer({W, H}, 256u, 63u, local);
    FRG::Core::LogInfo() << LogCategory() << "rays at most: " << plan.maxRaysPerFrame << FRG::Core::End();
    const FRG::Pipelines::DispatchSize groups = plan.groups;
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        const uint32_t pushed[2] = {1u, 256u};   // maxBounces, samples
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Tracing failed");
    if (!readback.Invalidate()) Fail("Reading the frame back failed");
    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    // In the uniform sky every path ends in 0.6, so every pixel of the left half must be 153 of 255.
    uint32_t off = 0;
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < W / 2; ++x) off += bytes[(size_t(y) * W + x) * 4] != 153;
    FRG::Core::LogInfo() << LogCategory() << "the uniform half: " << off << " of " << (W / 2) * H << " pixels not 153" << FRG::Core::End();
    if (!frgapp::WritePng(out, std::vector<uint8_t>(bytes, bytes + size_t(W) * H * 4), W, H)) Fail("Could not write the frame");

    return 0;
}
//@@ end
