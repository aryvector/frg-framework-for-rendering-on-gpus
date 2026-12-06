//@@ step 7
// Reference app — Lesson 111, GPU sorting and batching after culling. Follows apps/lesson111/README.md against the
// engine's API: objects.bin in a storage buffer; a 32 x 2 storage image cleared to red, as Lesson 107's, then shader.comp
// sorting the visible objects into it, read back; then the sorted order read from the image's second row, made into one
// draw command for each run of equal keys, written to --out as a third row under the two, and checked on the CPU: no id
// past the objects (Lesson 107's third rule), every visible object once, one run for each key, and each material in one
// piece.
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
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "../common/WritePng.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson111)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson111", "GPU sorting and batching after culling")
        .AddOption("out", "Where to write the order", std::filesystem::path("order.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 32, H = 2;

    // objects.bin: a count, three pad words, then a uvec4 for each object: visible, material, mesh, unused.
    std::ifstream df(folder / "objects.bin", std::ios::binary);
    const std::vector<char> draws((std::istreambuf_iterator<char>(df)), std::istreambuf_iterator<char>());
    if (draws.size() < 16) Fail("Could not read objects.bin");
    uint32_t count = 0;
    std::memcpy(&count, draws.data(), 4);
    if (draws.size() < 16 + size_t(count) * 16 || count > W) Fail("objects.bin is shorter than its count, or has more objects than slots");

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson111").SetValidation(true).Build(), "Creating the instance");
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    auto drawBuffer = Take(FRG::Resources::BufferBuilder().SetSize(draws.size()).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                               .Build(device, allocator), "Creating the object buffer");
    std::memcpy(drawBuffer.MappedData(), draws.data(), draws.size());
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator), "Creating the order image");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");

    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, drawBuffer.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(device, set);

    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout).Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W, 1, 1}, local);   // one invocation along x for each slot: 4 groups
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        // Cleared to red first, as Lesson 107's: a slot the shader does not write shows red, not black.
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Running the sort failed");
    if (!readback.Invalidate()) Fail("Reading the order back failed");
//@@ step 8

    // The order, from row 1: each slot's grey is its object's id x 8 / 255; the visible objects fill the first slots.
    struct Object { uint32_t visible, material, mesh, unused; };
    std::vector<Object> objects(count);
    std::memcpy(objects.data(), draws.data() + 16, size_t(count) * 16);
    uint32_t visible = 0;
    for (const Object& o : objects) visible += o.visible;
    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    std::vector<uint32_t> sorted;
    for (uint32_t slot = 0; slot < visible; ++slot) sorted.push_back(uint32_t(std::lround(bytes[(W + slot) * 4] / 8.0)));
    // Lesson 107's third rule first: an id at or past the object count names no object, and is never looked up.
    int pastCount = 0;
    for (uint32_t id : sorted) pastCount += id >= count ? 1 : 0;
    // One command for each run of equal keys: instanceCount the run's length, firstInstance its first slot. Each run is
    // a piece of the list, so Lesson 107's other two rules, ranges inside the list and no slot in two, hold already.
    struct Command { uint32_t material, mesh, instanceCount, firstInstance; };
    std::vector<Command> commands;
    for (uint32_t slot = 0; slot < sorted.size(); ++slot)
    {
        if (sorted[slot] >= count) continue;                    // no object: no draw
        const Object& o = objects[sorted[slot]];
        if (commands.empty() || commands.back().material != o.material || commands.back().mesh != o.mesh ||
            commands.back().firstInstance + commands.back().instanceCount != slot)
            commands.push_back({o.material, o.mesh, 0, slot});
        ++commands.back().instanceCount;
    }
    // The picture: the read-back's two rows, then row 2 from the commands: at each command's firstInstance, grey
    // instanceCount x 40 (at most 255); black elsewhere. Written now, so the checks see the commands as well as the order.
    std::vector<uint8_t> picture(bytes, bytes + size_t(W) * H * 4);
    picture.resize(size_t(W) * (H + 1) * 4, 0);
    for (uint32_t s = 0; s < W; ++s) picture[(2 * W + s) * 4 + 3] = 255;
    for (const Command& c : commands)
    {
        const uint8_t g = uint8_t(std::min<uint32_t>(c.instanceCount * 40u, 255u));
        uint8_t* px = &picture[(2 * W + c.firstInstance) * 4];
        px[0] = px[1] = px[2] = g;
    }
    if (!frgapp::WritePng(out, picture, W, H + 1)) Fail("Could not write the order");
    // What a sort must give: every visible object once and no culled one; each key in one run, so as many runs as there
    // are keys among the visible objects; and each material in one piece, so it is bound once.
    std::vector<uint32_t> times(count, 0u);
    for (uint32_t id : sorted)
        if (id < count) ++times[id];
    int wrongTimes = 0;
    for (uint32_t k = 0; k < count; ++k) wrongTimes += times[k] != objects[k].visible ? 1 : 0;
    std::vector<uint32_t> keys;
    for (const Object& o : objects)
        if (o.visible && std::find(keys.begin(), keys.end(), (o.material << 8) | o.mesh) == keys.end())
            keys.push_back((o.material << 8) | o.mesh);
    std::vector<uint32_t> materials;
    for (uint32_t k : keys)
        if (std::find(materials.begin(), materials.end(), k >> 8) == materials.end()) materials.push_back(k >> 8);
    size_t binds = 0;
    for (size_t c = 0; c < commands.size(); ++c) binds += c == 0 || commands[c].material != commands[c - 1].material ? 1 : 0;
    FRG::Core::LogInfo() << LogCategory() << visible << " visible objects, " << keys.size() << " keys, " << commands.size()
                   << " runs: " << commands.size() << " indirect draws; " << materials.size() << " materials, " << binds
                   << " binds" << FRG::Core::End();
    if (pastCount != 0 || wrongTimes != 0 || commands.size() != keys.size() || binds != materials.size())
    {
        FRG::Core::LogError() << LogCategory() << "ids past the " << count << " objects: " << pastCount
                        << "; objects in the list a wrong number of times: " << wrongTimes << "; runs: " << commands.size()
                        << " for " << keys.size() << " keys; binds: " << binds << " for " << materials.size() << " materials"
                        << FRG::Core::End();
        Fail("The sorted order breaks a rule: each material in one piece, each key one run, every visible object once");
    }
//@@ step 7
    return 0;
}
//@@ end
