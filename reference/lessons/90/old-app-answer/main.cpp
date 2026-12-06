//@@ step 7
// Reference app — Lesson 90, mesh and task shaders. Follows apps/lesson90/README.md against the engine's API: one task
// workgroup culls sixteen meshlets and launches a mesh workgroup for each survivor; drawn into a 128 x 128 image, read
// back and written to --out.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <MeshShading/MeshPipeline.hpp>
#include <Shaders/ShaderModule.hpp>
#include "../common/WritePng.hpp"

#include <cstdlib>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson90)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson90", "Mesh and task shaders")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 128, H = 128;

    // The stages, checked before anything is made (Lesson 89).
    FRG::MeshShading::MeshPipelineStages stages;
    stages.task = stages.mesh = stages.fragment = true;
    for (const std::string& m : FRG::MeshShading::ValidateMeshStages(stages)) Fail(m.c_str());
    auto task = Take(FRG::Shaders::LoadShaderCode(folder / "shader.task", FRG::Shaders::ShaderStage::Task), "Loading the task shader");
    auto mesh = Take(FRG::Shaders::LoadShaderCode(folder / "shader.mesh", FRG::Shaders::ShaderStage::Mesh), "Loading the mesh shader");
    const bool maintenance4 = FRG::MeshShading::NeedsMaintenance4(task.spirv) || FRG::MeshShading::NeedsMaintenance4(mesh.spirv);

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson90").SetValidation(true).Build(), "Creating the instance");
    FRG::Devices::DeviceBuilder builder;
    builder.SetPresentRequired(false);
    FRG::MeshShading::MeshSupport support;
    {
        auto probe = Take(FRG::Devices::DeviceBuilder(builder).Build(instance), "Creating a device to ask");
        support = FRG::MeshShading::QueryMeshSupport(probe.PhysicalHandle());
    }
    if (!support.extension || !support.meshShader || !support.taskShader)
        Fail("This GPU has no task and mesh shaders: VK_EXT_mesh_shader with its meshShader and taskShader features");
    static VkPhysicalDeviceMeshShaderFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
    features.meshShader = features.taskShader = VK_TRUE;
    static VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    v13.maintenance4 = maintenance4 ? VK_TRUE : VK_FALSE;   // LocalSizeId needs it
    builder.AddRequiredExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME).AddExtensionStruct(&features).AddExtensionStruct(&v13);
    auto device = Take(builder.Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");
    const auto drawMeshTasks = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(vkGetDeviceProcAddr(device.Handle(), "vkCmdDrawMeshTasksEXT"));
    if (drawMeshTasks == nullptr) Fail("vkCmdDrawMeshTasksEXT was not found");
    const FRG::MeshShading::GroupCount groups = FRG::MeshShading::SplitGroupCount(1u, support.limits, true);   // one task workgroup
    if (groups.x == 0u) Fail("One task workgroup does not fit this GPU's launch limits");

    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the image");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
    auto pipeline = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(task).AddShader(mesh).AddShader(folder / "shader.frag")
                             .SetCullMode(FRG::Pipelines::CullMode::None).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device), "Building the pipeline");

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = image.View();
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;   // black: where no meshlet was drawn
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {W, H}};
        ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachments = &ca;
        vkCmdBeginRendering(cb, &ri);
        pipeline.Bind(cb);
        const VkViewport vp{0.0f, 0.0f, float(W), float(H), 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {W, H}};
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sc);
        drawMeshTasks(cb, groups.x, groups.y, groups.z);
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Drawing failed");
    if (!readback.Invalidate()) Fail("Reading the image back failed");
    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    const std::vector<uint8_t> pixels(bytes, bytes + size_t(W) * H * 4);
    if (!frgapp::WritePng(out, pixels, W, H)) Fail("Could not write the image");
    FRG::Core::LogInfo() << LogCategory() << "one task workgroup; maintenance4 " << (maintenance4 ? "on" : "off") << FRG::Core::End();
    return 0;
}
