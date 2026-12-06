// The engine exerciser — one program that uses every part of the engine's object layer and checks what each part did.
// Not a lesson: a maintainer's check that the engine a learner is asked to write can exist. Each area prints PASS or FAIL;
// the program exits 0 only if every area passed and the validation layer reported nothing.
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Resources/Sampler.hpp>
#include <Descriptors/BindlessTable.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <RayTracing/RtPipelineBuilder.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <Presentation/Swapchain.hpp>
#include <Devices/Extensions.hpp>
#include <Shaders/PipelineVariants.hpp>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <vulkan/vulkan_win32.h>
#pragma comment(lib, "user32.lib")
#endif
#include <Shaders/ShaderModule.hpp>
#include <Sync/Sync.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace {
int g_failed = 0;
std::filesystem::path g_dir;             // a scratch folder for the shaders this program writes
void Area(const char* name, const std::function<bool()>& body) {
    const uint64_t before = FRG::Core::ValidationErrorsOnThisThread();
    bool ok = false;
    try { ok = body(); } catch (...) { ok = false; }
    const uint64_t validation = FRG::Core::ValidationErrorsOnThisThread() - before;
    if (validation) ok = false;
    std::printf("  %-34s %s%s\n", name, ok ? "PASS" : "FAIL", validation ? (" (" + std::to_string(validation) + " validation errors)").c_str() : "");
    if (!ok) ++g_failed;
}
bool g_lambdaOk = true;
#define EXPECT_IN_LAMBDA(cond) do { if (!(cond)) { std::printf("      expected: %s  (line %d)\n", #cond, __LINE__); g_lambdaOk = false; } } while (0)
#define EXPECT(cond) do { if (!(cond)) { std::printf("      expected: %s  (line %d)\n", #cond, __LINE__); return false; } } while (0)
std::filesystem::path WriteShader(const char* name, const char* glsl) {
    const auto path = g_dir / name; std::ofstream(path) << glsl; return path;
}
} // namespace

int main(int, char** argv) {
    g_dir = std::filesystem::temp_directory_path() / "frg_exerciser";
    std::filesystem::create_directories(g_dir);
    (void)argv;
    std::optional<FRG::Devices::Instance> instance;
    std::optional<FRG::Devices::Device> device;
    std::optional<FRG::GpuMemory::MemoryAllocator> allocator;
    std::optional<FRG::Commands::CommandPool> pool;

    Area("instance and device", [&] {
        auto i = FRG::Devices::InstanceBuilder().SetApplicationName("exerciser").Build(); EXPECT(i); instance.emplace(std::move(*i));
        EXPECT(instance->Handle() && !instance->EnumeratePhysicalDevices().empty());
        auto d = FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetComputeRequired(true).SetBufferDeviceAddress(true).SetTimelineSemaphores(true).SetDescriptorIndexing(true).Build(*instance);
        EXPECT(d); device.emplace(std::move(*d));
        EXPECT(device->Handle() && device->GraphicsQueue().Handle() && device->EnabledFeatures().timelineSemaphores);
        EXPECT(device->FindSupportedDepthFormat());
        EXPECT(device->FindMemoryType(~0u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));
        EXPECT(device->MaxUsableSampleCount() >= VK_SAMPLE_COUNT_1_BIT);
        return true;
    });
    if (!device) { std::printf("  no device: nothing else can run\n"); return 1; }

    Area("memory, buffers, images", [&] {
        FRG::GpuMemory::AllocatorDesc ad; ad.allocateFlags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        auto a = FRG::GpuMemory::MemoryAllocator::Create(*device, ad); EXPECT(a); allocator.emplace(std::move(*a));
        {
            auto b = FRG::Resources::BufferBuilder().SetSize(256).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                         .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
            EXPECT(b && b->IsHostVisible() && b->Size() == 256 && b->DeviceAddress());
            const uint32_t words[4] = {1, 2, 3, 4};
            EXPECT(b->Write(std::as_bytes(std::span(words))));
            EXPECT(!b->Write(std::as_bytes(std::span(words)), 250));                // runs past the end: refused
            EXPECT(std::memcmp(b->MappedData(), words, sizeof words) == 0);
            auto local = FRG::Resources::BufferBuilder().SetSize(64).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).Build(*device, *allocator);
            // Device-local memory is CPU-visible on some GPUs (lavapipe: all of it; resizable BAR) and not on others. Either way,
            // Write must agree with IsHostVisible: work when it is, refuse when it is not.
            EXPECT(local && bool(local->Write(std::as_bytes(std::span(words)))) == local->IsHostVisible());
            auto img = FRG::Resources::ImageBuilder().SetExtent(32, 16).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                           .Build(*device, *allocator);
            EXPECT(img && img->Handle() && img->View() && img->Extent().width == 32 && !img->IsBorrowed());
        }
        {   // StageUpload: into a device-local buffer through staging, then back out, word for word.
            FRG::Commands::CommandPoolDesc upd; upd.queueFamily = device->GraphicsQueue().FamilyIndex(); auto up = FRG::Commands::CommandPool::Create(*device, upd); EXPECT(up);
            auto dst = FRG::Resources::BufferBuilder().SetSize(64).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator);
            auto back = FRG::Resources::BufferBuilder().SetSize(64).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
            EXPECT(dst && back);
            uint32_t words16[16]; for (uint32_t i = 0; i < 16; ++i) words16[i] = 1000u + i;
            std::optional<FRG::Resources::Buffer> staging;
            EXPECT(FRG::Commands::ImmediateSubmit(*device, *up, [&](VkCommandBuffer c) {
                auto st = FRG::Resources::StageUpload(*device, *allocator, c, *dst, std::as_bytes(std::span(words16))); if (st) staging.emplace(std::move(*st));
                VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
                vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
                const VkBufferCopy all{0, 0, 64}; vkCmdCopyBuffer(c, dst->Handle(), back->Handle(), 1, &all);
                VkMemoryBarrier hb{}; hb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; hb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; hb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
                vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &hb, 0, nullptr, 0, nullptr); }));
            EXPECT(staging && std::memcmp(back->MappedData(), words16, 64) == 0);
            g_lambdaOk = true;
            uint32_t tooMany[32]{}; EXPECT(FRG::Commands::ImmediateSubmit(*device, *up, [&](VkCommandBuffer c) { EXPECT_IN_LAMBDA(!FRG::Resources::StageUpload(*device, *allocator, c, *dst, std::as_bytes(std::span(tooMany)))); }));
            EXPECT(g_lambdaOk);                                                  // the check inside the recording, now counted
        }
        const auto s = allocator->Stats();
        EXPECT(s.liveAllocations == 0 && s.usedBytes == 0);                      // everything returned, and merged
        allocator->TrimEmptyBlocks();
        EXPECT(allocator->Stats().blockCount == 0);
        return true;
    });

    Area("commands and synchronisation", [&] {
        FRG::Commands::CommandPoolDesc pd; pd.queueFamily = device->GraphicsQueue().FamilyIndex();
        auto p = FRG::Commands::CommandPool::Create(*device, pd); EXPECT(p); pool.emplace(std::move(*p));
        EXPECT(pool->AllocatePrimary() && pool->AllocatePrimary(3) && pool->AllocateSecondary(2) && pool->Reset());
        auto fence = FRG::Sync::FenceBuilder().SetSignalled(true).Build(*device); EXPECT(fence && fence->IsSignalled());
        EXPECT(fence->Wait(0) && fence->Reset() && !fence->IsSignalled());
        const auto timedOut = fence->Wait(1000);                                  // unsignalled: a timeout, which is not a failure
        EXPECT(!timedOut && timedOut.GetError().Code() == FRG::Core::ErrorCode::Timeout);
        auto binary = FRG::Sync::SemaphoreBuilder().Build(*device); EXPECT(binary && binary->Handle() && !binary->IsTimeline());
        auto timeline = FRG::Sync::TimelineSemaphore::Create(*device, 5); EXPECT(timeline && timeline->Value() && *timeline->Value() == 5);
        EXPECT(timeline->Signal(9) && *timeline->Value() == 9 && timeline->WaitFor(9, 0));
        auto st = FRG::Sync::Semaphore::CreateTimeline(*device, 3); EXPECT(st && st->IsTimeline() && st->WaitValue(3, 0));
        const auto stLate = st->WaitValue(5, 1000); EXPECT(!stLate && stLate.GetError().Code() == FRG::Core::ErrorCode::Timeout);
        EXPECT(!binary->WaitValue(1, 0));                                        // a binary semaphore has no value: refused
        const auto notYet = timeline->WaitFor(20, 1000);
        EXPECT(!notYet && notYet.GetError().Code() == FRG::Core::ErrorCode::Timeout);
        // A real submission through SubmitBuilder: an empty command buffer that signals the timeline to 10.
        auto cb = pool->AllocatePrimary(); EXPECT(cb);
        VkCommandBufferBeginInfo bi{}; bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; vkBeginCommandBuffer(*cb, &bi); vkEndCommandBuffer(*cb);
        EXPECT(FRG::Sync::SubmitBuilder().AddCommandBuffer(*cb).AddSignal(timeline->Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 10).Submit(device->GraphicsQueue()));
        EXPECT(timeline->WaitFor(10) && *timeline->Value() == 10);
        return true;
    });

    Area("descriptors, compute, readback", [&] {
        auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(*device);
        EXPECT(layout && layout->Handle() && layout->Bindings().size() == 1);
        auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(2).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(*device); EXPECT(sets);
        std::vector<VkDescriptorSet> many;
        for (int i = 0; i < 5; ++i) { auto s = sets->Allocate(*layout); EXPECT(s); many.push_back(*s); }   // 5 sets, 2 a pool: three pools
        auto buffer = FRG::Resources::BufferBuilder().SetSize(64 * 4).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        EXPECT(buffer);
        const VkDescriptorBufferInfo info{buffer->Handle(), 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w{}; w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w.dstSet = many.back(); w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &info;
        vkUpdateDescriptorSets(device->Handle(), 1, &w, 0, nullptr);
        const auto shader = WriteShader("fill.comp", "#version 460\nlayout(local_size_x = 64) in;\nlayout(set = 0, binding = 0) buffer B { uint v[]; } b;\n"
                                                     "layout(push_constant) uniform P { uint k; } p;\nvoid main() { b.v[gl_GlobalInvocationID.x] = gl_GlobalInvocationID.x * p.k; }\n");
        auto module = FRG::Shaders::ShaderModule::FromFile(*device, shader); EXPECT(module && module->Handle() && module->Stage() == FRG::Shaders::ShaderStage::Compute && !module->Spirv().empty());
        auto pipeline = FRG::Pipelines::ComputePipelineBuilder().SetShader(shader).AddDescriptorSetLayout(*layout).AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, 4).Build(*device);
        EXPECT(pipeline && pipeline->Handle() && pipeline->Layout() && pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_COMPUTE);
        const VkDescriptorSet set = many.back();
        EXPECT(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
            pipeline->Bind(cb);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0, 1, &set, 0, nullptr);
            const uint32_t k = 3; vkCmdPushConstants(cb, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, 4, &k);
            vkCmdDispatch(cb, 1, 1, 1);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        }));
        const auto* v = static_cast<const uint32_t*>(buffer->MappedData());
        for (uint32_t i = 0; i < 64; ++i) EXPECT(v[i] == i * 3u);
        sets->ResetPools();
        EXPECT(sets->Allocate(*layout));
        return true;
    });

    // Read an RGBA8 image back: it must be in TRANSFER_SRC_OPTIMAL when this records.
    auto readImage = [&](VkCommandBuffer cb, const FRG::Resources::Image& img, const FRG::Resources::Buffer& into) {
        VkBufferImageCopy c{}; c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; c.imageExtent = {img.Extent().width, img.Extent().height, 1};
        vkCmdCopyImageToBuffer(cb, img.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, into.Handle(), 1, &c);
        VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    };

    Area("graphics pipeline, a drawn triangle", [&] {
        const auto vert = WriteShader("tri.vert", "#version 460\nconst vec2 p[3] = vec2[](vec2(-0.8, -0.8), vec2(0.8, -0.8), vec2(0.0, 0.8));\n"
                                                  "void main() { gl_Position = vec4(p[gl_VertexIndex], 0.0, 1.0); }\n");
        const auto frag = WriteShader("tri.frag", "#version 460\nlayout(location = 0) out vec4 c;\nvoid main() { c = vec4(1.0, 0.0, 0.0, 1.0); }\n");
        {   // A vertex layout from reflection: vec2 at 0, vec3 at 8, one binding of stride 20.
            const auto vin = WriteShader("inputs.vert", "#version 460\nlayout(location = 0) in vec2 pos;\nlayout(location = 1) in vec3 colour;\n"
                "layout(location = 0) out vec3 c;\nvoid main() { c = colour; gl_Position = vec4(pos, 0.0, 1.0); }\n");
            const auto fin = WriteShader("inputs.frag", "#version 460\nlayout(location = 0) in vec3 c;\nlayout(location = 0) out vec4 o;\nvoid main() { o = vec4(c, 1.0); }\n");
            auto code = FRG::Shaders::LoadShaderCode(vin); EXPECT(code); auto refl = FRG::Shaders::ReflectSpirv(code->spirv); EXPECT(refl);
            FRG::Pipelines::GraphicsPipelineBuilder vb; vb.AddShader(vin).AddShader(fin).AddVertexLayoutFromReflection(*refl, 0, 20).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
            const auto& at = vb.Desc().vertexAttributes;
            EXPECT(at.size() == 2 && vb.Desc().vertexBindings.size() == 1 && vb.Desc().vertexBindings[0].stride == 20);
            EXPECT(at[0].location == 0 && at[0].format == VK_FORMAT_R32G32_SFLOAT && at[0].offset == 0);
            EXPECT(at[1].location == 1 && at[1].format == VK_FORMAT_R32G32B32_SFLOAT && at[1].offset == 8);
            EXPECT(vb.Build(*device));
        }
        auto pipeline = FRG::Pipelines::GraphicsPipelineBuilder().AddShader(vert).AddShader(frag).SetCullMode(FRG::Pipelines::CullMode::None)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(*device);
        EXPECT(pipeline && pipeline->Handle() && pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_GRAPHICS);
        auto target = FRG::Resources::ImageBuilder().SetExtent(64, 64).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator);
        auto out = FRG::Resources::BufferBuilder().SetSize(64 * 64 * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        EXPECT(target && out);
        EXPECT(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
            FRG::Resources::TransitionImage(cb, target->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo ca{}; ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = target->View();
            ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            ca.clearValue.color = {{0.0f, 0.0f, 1.0f, 1.0f}};
            VkRenderingInfo ri{}; ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {64, 64}}; ri.layerCount = 1;
            ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
            vkCmdBeginRendering(cb, &ri);
            pipeline->Bind(cb);
            const VkViewport vp{0, 0, 64, 64, 0, 1}; const VkRect2D sc{{0, 0}, {64, 64}};
            vkCmdSetViewport(cb, 0, 1, &vp); vkCmdSetScissor(cb, 0, 1, &sc);
            vkCmdDraw(cb, 3, 1, 0, 0);
            vkCmdEndRendering(cb);
            FRG::Resources::TransitionImage(cb, target->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            readImage(cb, *target, *out);
        }));
        const auto* px = static_cast<const uint8_t*>(out->MappedData());
        auto at = [&](int x, int y) { const uint8_t* q = px + (y * 64 + x) * 4; return std::array<int, 4>{q[0], q[1], q[2], q[3]}; };
        EXPECT((at(32, 32) == std::array<int, 4>{255, 0, 0, 255}));                // inside: the fragment shader's red
        EXPECT((at(0, 0) == std::array<int, 4>{0, 0, 255, 255}));                  // outside: the clear colour
        EXPECT((at(2, 62) == std::array<int, 4>{0, 0, 255, 255}));
        return true;
    });

    Area("sampler, an uploaded texture", [&] {
        auto sampler = FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Nearest).SetAddressMode(FRG::Resources::AddressMode::ClampToEdge).Build(*device);
        EXPECT(sampler && sampler->Handle());
        const uint32_t texels[4] = {0xff0000ffu, 0xff00ff00u, 0xffff0000u, 0xff808080u};    // RGBA8 as little-endian words
        auto staging = FRG::Resources::BufferBuilder().SetSize(sizeof texels).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        auto tex = FRG::Resources::ImageBuilder().SetExtent(2, 2).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                       .Build(*device, *allocator);
        auto result = FRG::Resources::BufferBuilder().SetSize(16).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        EXPECT(staging && tex && result && staging->Write(std::as_bytes(std::span(texels))));
        auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(*device);
        auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(*device);
        EXPECT(layout && sets);
        auto set = sets->Allocate(*layout); EXPECT(set);
        const VkDescriptorImageInfo ii{sampler->Handle(), tex->View(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        const VkDescriptorBufferInfo bi{result->Handle(), 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w[2]{}; for (auto& x : w) { x.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; x.dstSet = *set; x.descriptorCount = 1; }
        w[0].dstBinding = 0; w[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[0].pImageInfo = &ii;
        w[1].dstBinding = 1; w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[1].pBufferInfo = &bi;
        vkUpdateDescriptorSets(device->Handle(), 2, w, 0, nullptr);
        const auto shader = WriteShader("sample.comp", "#version 460\nlayout(local_size_x = 4) in;\nlayout(set = 0, binding = 0) uniform sampler2D t;\n"
            "layout(set = 0, binding = 1) buffer R { uint v[]; } r;\n"
            "void main() { uint i = gl_GlobalInvocationID.x; vec2 uv = vec2(0.25 + 0.5 * float(i & 1u), 0.25 + 0.5 * float(i >> 1)); r.v[i] = packUnorm4x8(texture(t, uv)); }\n");
        auto pipeline = FRG::Pipelines::ComputePipelineBuilder().SetShader(shader).AddDescriptorSetLayout(*layout).Build(*device); EXPECT(pipeline);
        const VkDescriptorSet s = *set;
        EXPECT(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
            FRG::Resources::TransitionImage(cb, tex->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkBufferImageCopy c{}; c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; c.imageExtent = {2, 2, 1};
            vkCmdCopyBufferToImage(cb, staging->Handle(), tex->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
            FRG::Resources::TransitionImage(cb, tex->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            pipeline->Bind(cb);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0, 1, &s, 0, nullptr);
            vkCmdDispatch(cb, 1, 1, 1);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        }));
        const auto* v = static_cast<const uint32_t*>(result->MappedData());
        for (int i = 0; i < 4; ++i) EXPECT(v[i] == texels[i]);
        return true;
    });

    Area("command buffer states, cache, writer", [&] {
        auto p2 = FRG::Commands::CommandPoolBuilder().SetQueueFamily(device->GraphicsQueue().FamilyIndex()).SetResettable(true).Build(*device); EXPECT(p2);
        auto raw = p2->AllocatePrimary(); EXPECT(raw);
        FRG::Commands::CommandBuffer cb(*raw);
        EXPECT(cb.State() == FRG::Commands::RecordingState::Initial && !cb.End());            // End before Begin: refused
        EXPECT(cb.Begin() && cb.State() == FRG::Commands::RecordingState::Recording && !cb.Begin());   // Begin twice: refused
        EXPECT(cb.End() && cb.State() == FRG::Commands::RecordingState::Executable);
        auto fence = FRG::Sync::Fence::Create(*device); EXPECT(fence);
        EXPECT(FRG::Sync::SubmitBuilder().AddCommandBuffer(cb.Handle()).Submit(device->GraphicsQueue(), fence->Handle()));
        cb.MarkSubmitted(); EXPECT(cb.State() == FRG::Commands::RecordingState::Pending && !cb.Begin());   // still pending: refused
        EXPECT(fence->Wait()); cb.MarkComplete(); EXPECT(cb.State() == FRG::Commands::RecordingState::Invalid);   // complete, begun ONE_TIME_SUBMIT (Begin's default): Invalid, as Vulkan says
        EXPECT(!cb.Begin() && cb.Reset() && cb.State() == FRG::Commands::RecordingState::Initial);   // Begin never resets: Reset first
        EXPECT(cb.Begin() && cb.End());
        // The pipeline cache: a missing file starts empty; one saved and reloaded is accepted.
        const auto cacheFile = g_dir / "pipeline.cache"; std::filesystem::remove(cacheFile);
        auto empty = FRG::Pipelines::PipelineCache::FromFile(*device, cacheFile); EXPECT(empty && empty->Handle());
        const auto shader = WriteShader("cached.comp", "#version 460\nlayout(local_size_x = 1) in;\nvoid main() {}\n");
        auto piped = FRG::Pipelines::ComputePipelineBuilder().SetShader(shader).SetCache(*empty).Build(*device); EXPECT(piped);
        EXPECT(empty->SaveToFile(cacheFile) && std::filesystem::file_size(cacheFile) >= 32u);
        auto reloaded = FRG::Pipelines::PipelineCache::FromFile(*device, cacheFile); EXPECT(reloaded && reloaded->Handle());
        // The descriptor writer wires a storage buffer; a dispatch through it writes 7 into word 0.
        auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(*device);
        auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(*device);
        auto buf = FRG::Resources::BufferBuilder().SetSize(16).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        EXPECT(layout && sets && buf);
        auto set = sets->Allocate(*layout); EXPECT(set);
        FRG::Descriptors::DescriptorWriter().WriteBuffer(0, buf->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(*device, *set);
        const auto seven = WriteShader("seven.comp", "#version 460\nlayout(local_size_x = 1) in;\nlayout(set = 0, binding = 0) buffer B { uint v[]; } b;\nvoid main() { b.v[0] = 7u; }\n");
        auto pl = FRG::Pipelines::ComputePipelineBuilder().SetShader(seven).AddDescriptorSetLayout(*layout).Build(*device); EXPECT(pl);
        const VkDescriptorSet s = *set;
        EXPECT(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer c) {
            pl->Bind(c); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl->Layout(), 0, 1, &s, 0, nullptr); vkCmdDispatch(c, 1, 1, 1);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        }));
        EXPECT(static_cast<const uint32_t*>(buf->MappedData())[0] == 7u);
        return true;
    });

    // A one-dispatch compute run: bind, push, dispatch, make the writes visible to the host.
    auto dispatchOnce = [&](const FRG::Pipelines::Pipeline& pl, VkDescriptorSet set, const void* push, uint32_t pushSize) {
        return FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer c) {
            pl.Bind(c); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl.Layout(), 0, 1, &set, 0, nullptr);
            if (pushSize) vkCmdPushConstants(c, pl.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, pushSize, push);
            vkCmdDispatch(c, 1, 1, 1);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        });
    };

    Area("layouts from reflection", [&] {
        const auto shader = WriteShader("reflect.comp", "#version 460\nlayout(local_size_x = 4) in;\nlayout(set = 0, binding = 0) readonly buffer In { uint v[]; } src;\n"
            "layout(set = 0, binding = 1) buffer Out { uint v[]; } dst;\nlayout(push_constant) uniform P { uint add; } p;\n"
            "void main() { uint i = gl_GlobalInvocationID.x; dst.v[i] = src.v[i] + p.add; }\n");
        auto module = FRG::Shaders::ShaderModule::FromFile(*device, shader); EXPECT(module);
        auto reflected = FRG::Shaders::ReflectSpirv(module->Spirv()); EXPECT(reflected && reflected->bindings.size() == 2 && reflected->pushConstantSize == 4);
        auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddFromReflection(*reflected, 0).AddFromReflection(*reflected, 0).Build(*device);   // twice: merged, not doubled
        EXPECT(layout && layout->Bindings().size() == 2);
        for (const auto& b : layout->Bindings()) EXPECT(b.type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER && (b.stages & VK_SHADER_STAGE_COMPUTE_BIT));
        auto pl = FRG::Pipelines::ComputePipelineBuilder().SetShader(*module).AddDescriptorSetLayout(*layout).AddLayoutFromReflection(*reflected).Build(*device); EXPECT(pl);
        auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2).Build(*device);
        auto in = FRG::Resources::BufferBuilder().SetSize(16).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        auto outb = FRG::Resources::BufferBuilder().SetSize(16).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        EXPECT(sets && in && outb);
        const uint32_t values[4] = {10, 20, 30, 40}; EXPECT(in->Write(std::as_bytes(std::span(values))));
        auto set = sets->Allocate(*layout); EXPECT(set);
        FRG::Descriptors::DescriptorWriter().WriteBuffer(0, in->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
                               .WriteBuffer(1, outb->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(*device, *set);
        const uint32_t add = 5; EXPECT(dispatchOnce(*pl, *set, &add, 4));
        const auto* r = static_cast<const uint32_t*>(outb->MappedData());
        for (int i = 0; i < 4; ++i) EXPECT(r[i] == values[i] + 5u);
        return true;
    });

    Area("bindless table", [&] {
        auto table = FRG::Descriptors::BindlessTable::Create(*device, 3, 1); EXPECT(table && table->Handle() && table->Layout() && table->Capacity() == 3 && table->Used() == 0);
        auto sampler = FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Nearest).Build(*device); EXPECT(sampler);
        const uint32_t colours[3] = {0xff0000ffu, 0xff00ff00u, 0xffff0000u};
        std::vector<FRG::Resources::Image> textures; std::vector<FRG::Resources::Buffer> stagings;
        for (uint32_t c : colours) {
            auto t = FRG::Resources::ImageBuilder().SetExtent(1, 1).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(*device, *allocator);
            auto st = FRG::Resources::BufferBuilder().SetSize(4).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
            EXPECT(t && st && st->Write(std::as_bytes(std::span(&c, 1)))); textures.push_back(std::move(*t)); stagings.push_back(std::move(*st));
        }
        EXPECT(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer c) {
            for (size_t i = 0; i < textures.size(); ++i) {
                FRG::Resources::TransitionImage(c, textures[i].Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                VkBufferImageCopy cp{}; cp.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; cp.imageExtent = {1, 1, 1};
                vkCmdCopyBufferToImage(c, stagings[i].Handle(), textures[i].Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
                FRG::Resources::TransitionImage(c, textures[i].Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            }
        }));
        std::vector<uint32_t> idx;
        for (auto& t : textures) { auto i = table->Add(t.View(), sampler->Handle()); EXPECT(i); idx.push_back(*i); }
        EXPECT(table->Used() == 3 && !table->Add(textures[0].View(), sampler->Handle()));          // full: refused
        EXPECT(table->Remove(idx[1]) && !table->Remove(idx[1]) && table->Used() == 2);              // a double Remove is refused
        EXPECT(!table->Add(textures[1].View(), sampler->Handle()));                                  // the slot waits for its frame
        table->EndFrame();                                                                             // one frame in flight: now free
        auto again = table->Add(textures[1].View(), sampler->Handle()); EXPECT(again && *again == idx[1]);   // only the removed index comes back
        // A shader reads each texture through the table by index.
        auto outLayout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(*device); EXPECT(outLayout);
        const auto shader = WriteShader("bindless.comp", "#version 460\n#extension GL_EXT_nonuniform_qualifier : require\nlayout(local_size_x = 3) in;\n"
            "layout(set = 0, binding = 0) uniform sampler2D textures[];\nlayout(set = 1, binding = 0) buffer R { uint v[]; } r;\n"
            "void main() { uint i = gl_GlobalInvocationID.x; r.v[i] = packUnorm4x8(texture(textures[nonuniformEXT(i)], vec2(0.5))); }\n");
        auto pl = FRG::Pipelines::ComputePipelineBuilder().SetShader(shader).AddDescriptorSetLayout(table->Layout()).AddDescriptorSetLayout(*outLayout).Build(*device); EXPECT(pl);
        auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(*device);
        auto result = FRG::Resources::BufferBuilder().SetSize(12).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        EXPECT(sets && result);
        auto outSet = sets->Allocate(*outLayout); EXPECT(outSet);
        FRG::Descriptors::DescriptorWriter().WriteBuffer(0, result->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(*device, *outSet);
        const VkDescriptorSet both[2] = {table->Handle(), *outSet};
        EXPECT(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer c) {
            pl->Bind(c); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl->Layout(), 0, 2, both, 0, nullptr); vkCmdDispatch(c, 1, 1, 1);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        }));
        const auto* v = static_cast<const uint32_t*>(result->MappedData());
        for (int i = 0; i < 3; ++i) EXPECT(v[idx[i]] == colours[i]);
        return true;
    });

    Area("ray tracing pipeline, traced rays", [&] {
        // Its own device: ray tracing pipelines, acceleration structures, device addresses.
        VkPhysicalDeviceAccelerationStructureFeaturesKHR asf{}; asf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR; asf.accelerationStructure = VK_TRUE;
        VkPhysicalDeviceRayTracingPipelineFeaturesKHR rtf{}; rtf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR; rtf.rayTracingPipeline = VK_TRUE;
        auto dev = FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetComputeRequired(true).SetBufferDeviceAddress(true)
                       .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
                       .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&asf).AddExtensionStruct(&rtf).Build(*instance);
        EXPECT(dev);
        const VkDevice d = dev->Handle();
        FRG::GpuMemory::AllocatorDesc ad; ad.allocateFlags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        auto alloc = FRG::GpuMemory::MemoryAllocator::Create(*dev, ad); EXPECT(alloc);
        FRG::Commands::CommandPoolDesc pd; pd.queueFamily = dev->GraphicsQueue().FamilyIndex();
        auto cmds = FRG::Commands::CommandPool::Create(*dev, pd); EXPECT(cmds);
        auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(vkGetDeviceProcAddr(d, "vkGetAccelerationStructureBuildSizesKHR"));
        auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(vkGetDeviceProcAddr(d, "vkCreateAccelerationStructureKHR"));
        auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(vkGetDeviceProcAddr(d, "vkDestroyAccelerationStructureKHR"));
        auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(vkGetDeviceProcAddr(d, "vkCmdBuildAccelerationStructuresKHR"));
        auto asAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(vkGetDeviceProcAddr(d, "vkGetAccelerationStructureDeviceAddressKHR"));
        auto groupHandles = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(vkGetDeviceProcAddr(d, "vkGetRayTracingShaderGroupHandlesKHR"));
        auto traceRays = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(vkGetDeviceProcAddr(d, "vkCmdTraceRaysKHR"));
        EXPECT(getSizes && createAs && destroyAs && buildAs && asAddress && groupHandles && traceRays);
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) {
            auto b = FRG::Resources::BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*dev, *alloc);
            if (b && data) std::memcpy(b->MappedData(), data, size_t(size));
            return b;
        };
        std::vector<VkAccelerationStructureKHR> structures; std::vector<FRG::Resources::Buffer> keep;
        auto buildOne = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& g, uint32_t count) -> VkDeviceAddress {
            VkAccelerationStructureBuildGeometryInfoKHR info{}; info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
            info.type = type; info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; info.geometryCount = 1; info.pGeometries = &g;
            VkAccelerationStructureBuildSizesInfoKHR sz{}; sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sz);
            auto storage = FRG::Resources::BufferBuilder().SetSize(sz.accelerationStructureSize).AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT).Build(*dev, *alloc);
            auto scratch = FRG::Resources::BufferBuilder().SetSize(sz.buildScratchSize + 256).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT).Build(*dev, *alloc);
            if (!storage || !scratch) return 0;
            VkAccelerationStructureCreateInfoKHR ci{}; ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage->Handle(); ci.size = sz.accelerationStructureSize; ci.type = type;
            VkAccelerationStructureKHR as = VK_NULL_HANDLE; if (createAs(d, &ci, nullptr, &as) != VK_SUCCESS) return 0;
            structures.push_back(as);
            info.dstAccelerationStructure = as; info.scratchData.deviceAddress = (*scratch->DeviceAddress() + 255u) & ~VkDeviceAddress(255u);
            const VkAccelerationStructureBuildRangeInfoKHR range{count, 0, 0, 0}; const auto* ranges = &range;
            if (!FRG::Commands::ImmediateSubmit(*dev, *cmds, [&](VkCommandBuffer c) {
                VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR; mb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
                vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, 0, 1, &mb, 0, nullptr, 0, nullptr);
                buildAs(c, 1, &info, &ranges); })) return 0;
            keep.push_back(std::move(*storage)); keep.push_back(std::move(*scratch));
            VkAccelerationStructureDeviceAddressInfoKHR ai{}; ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = as;
            return asAddress(d, &ai);
        };
        bool ok = false;
        {
            const float vertices[] = {-0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f, 0.5f, 0.0f}; const uint32_t indices[] = {0, 1, 2};
            auto vb = hostBuffer(sizeof vertices, input, vertices); auto ib = hostBuffer(sizeof indices, input, indices);
            if (vb && ib) {
                FRG::RayTracing::TriangleMeshDesc mesh; mesh.vertexAddress = *vb->DeviceAddress(); mesh.vertexCount = 3; mesh.vertexStride = 12; mesh.indexAddress = *ib->DeviceAddress(); mesh.indexCount = 3;
                const FRG::RayTracing::BlasGeometry bg = FRG::RayTracing::DescribeTriangles(mesh);
                const VkDeviceAddress blas = buildOne(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg.geometry, bg.range.primitiveCount);
                FRG::RayTracing::AsInstanceDesc id; id.transform = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; id.blas = blas; id.mask = 0xFFu;
                const auto inst = FRG::RayTracing::MakeInstance(id);
                auto instances = inst ? hostBuffer(sizeof(VkAccelerationStructureInstanceKHR), input, &*inst) : decltype(hostBuffer(0, 0, nullptr)){FRG::Core::Error(FRG::Core::ErrorCode::InvalidArgument, "")};
                if (blas && instances) {
                    VkAccelerationStructureGeometryKHR tg{}; tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
                    tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR; tg.geometry.instances.data.deviceAddress = *instances->DeviceAddress();
                    const VkDeviceAddress tlas = buildOne(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, 1);
                    // The pipeline: ray generation, miss (blue), closest hit (red).
                    const auto rgen = WriteShader("trace.rgen", "#version 460\n#extension GL_EXT_ray_tracing : require\nlayout(location = 0) rayPayloadEXT vec3 colour;\n"
                        "layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;\nlayout(set = 0, binding = 1, rgba8) uniform writeonly image2D frame;\n"
                        "void main() { vec2 p = (vec2(gl_LaunchIDEXT.xy) + 0.5) / vec2(gl_LaunchSizeEXT.xy) * 2.0 - 1.0;\n"
                        "  traceRayEXT(scene, gl_RayFlagsOpaqueEXT, 0xFF, 0, 0, 0, vec3(p, -1.0), 0.0, vec3(0.0, 0.0, 1.0), 10.0, 0);\n"
                        "  imageStore(frame, ivec2(gl_LaunchIDEXT.xy), vec4(colour, 1.0)); }\n");
                    const auto rmiss = WriteShader("trace.rmiss", "#version 460\n#extension GL_EXT_ray_tracing : require\nlayout(location = 0) rayPayloadInEXT vec3 colour;\nvoid main() { colour = vec3(0.0, 0.0, 1.0); }\n");
                    const auto rchit = WriteShader("trace.rchit", "#version 460\n#extension GL_EXT_ray_tracing : require\nlayout(location = 0) rayPayloadInEXT vec3 colour;\nvoid main() { colour = vec3(1.0, 0.0, 0.0); }\n");
                    auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                                      .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR).Build(*dev);
                    FRG::RayTracing::RtPipelineBuilder rb;
                    const uint32_t sg = rb.AddShader(rgen, FRG::Shaders::ShaderStage::RayGeneration), sm = rb.AddShader(rmiss, FRG::Shaders::ShaderStage::Miss), sh = rb.AddShader(rchit, FRG::Shaders::ShaderStage::ClosestHit);
                    rb.AddGeneralGroup(sg); rb.AddGeneralGroup(sm); rb.AddTriangleHitGroup(sh);
                    if (layout) rb.AddDescriptorSetLayout(layout->Handle());
                    auto pipeline = rb.Build(*dev);
                    auto frame = FRG::Resources::ImageBuilder().SetExtent(32, 32).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*dev, *alloc);
                    auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                                    .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1).Build(*dev);
                    if (tlas && layout && pipeline && frame && sets && pipeline->BindPoint() == VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR) {
                        auto set = sets->Allocate(*layout);
                        FRG::Descriptors::DescriptorWriter().WriteAccelerationStructure(0, structures.back()).WriteImage(1, frame->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE).Update(*dev, *set);
                        // The shader binding table, laid out by PlanSbt and filled by FillSbt.
                        VkPhysicalDeviceRayTracingPipelinePropertiesKHR rp{}; rp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
                        VkPhysicalDeviceProperties2 p2{}; p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2; p2.pNext = &rp; vkGetPhysicalDeviceProperties2(dev->PhysicalHandle(), &p2);
                        FRG::RayTracing::SbtLimits lim; lim.handleSize = rp.shaderGroupHandleSize; lim.handleAlignment = rp.shaderGroupHandleAlignment; lim.baseAlignment = rp.shaderGroupBaseAlignment; lim.maxStride = rp.maxShaderGroupStride;
                        const FRG::RayTracing::SbtLayout sbt = FRG::RayTracing::PlanSbt(lim, 1, 1, 0);
                        std::vector<std::byte> handles(size_t(3) * lim.handleSize);
                        const bool got = groupHandles(d, pipeline->Handle(), 0, 3, handles.size(), handles.data()) == VK_SUCCESS;
                        auto table = FRG::Resources::BufferBuilder().SetSize(sbt.totalSize + lim.baseAlignment).AddUsage(VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                                         .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*dev, *alloc);
                        auto out = FRG::Resources::BufferBuilder().SetSize(32 * 32 * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*dev, *alloc);
                        if (got && table && out && set) {
                            const VkDeviceAddress base = (*table->DeviceAddress() + lim.baseAlignment - 1) & ~VkDeviceAddress(lim.baseAlignment - 1);
                            std::byte* bytes = static_cast<std::byte*>(table->MappedData()) + (base - *table->DeviceAddress());
                            const uint32_t miss[] = {1}, hit[] = {2};
                            if (FRG::RayTracing::FillSbt(std::span(bytes, size_t(sbt.totalSize)), sbt, lim, handles, 0, miss, hit, {})) {
                                auto region = [&](const FRG::RayTracing::SbtRegion& r) { return VkStridedDeviceAddressRegionKHR{r.size ? base + r.offset : 0, r.stride, r.size}; };
                                const auto rgR = region(sbt.raygen), mR = region(sbt.miss), hR = region(sbt.hit), cR = region(sbt.callable);
                                const VkDescriptorSet ds = *set;
                                const bool traced = bool(FRG::Commands::ImmediateSubmit(*dev, *cmds, [&](VkCommandBuffer c) {
                                    VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR; mb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
                                    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, 0, 1, &mb, 0, nullptr, 0, nullptr);
                                    FRG::Resources::TransitionImage(c, frame->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
                                    pipeline->Bind(c); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline->Layout(), 0, 1, &ds, 0, nullptr);
                                    traceRays(c, &rgR, &mR, &hR, &cR, 32, 32, 1);
                                    FRG::Resources::TransitionImage(c, frame->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                                    VkBufferImageCopy cp{}; cp.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; cp.imageExtent = {32, 32, 1};
                                    vkCmdCopyImageToBuffer(c, frame->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out->Handle(), 1, &cp);
                                    VkMemoryBarrier hb{}; hb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; hb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; hb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
                                    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &hb, 0, nullptr, 0, nullptr);
                                }));
                                const auto* px = static_cast<const uint8_t*>(out->MappedData());
                                auto at = [&](int x, int y) { const uint8_t* q = px + (y * 32 + x) * 4; return std::array<int, 3>{q[0], q[1], q[2]}; };
                                if (!traced) std::printf("      the trace did not run\n");
                                else if (at(16, 16) != std::array<int, 3>{255, 0, 0}) std::printf("      the centre is not the closest-hit red\n");
                                else if (at(0, 0) != std::array<int, 3>{0, 0, 255} || at(31, 31) != std::array<int, 3>{0, 0, 255}) std::printf("      a corner is not the miss blue\n");
                                else ok = true;
                            } else std::printf("      FillSbt refused the table\n");
                        } else std::printf("      the group handles, the table or the readback could not be made\n");
                    } else std::printf("      the scene, the pipeline or its resources could not be made\n");
                }
            }
        }
        for (auto as : structures) destroyAs(d, as, nullptr);
        keep.clear();
        return ok;
    });

    Area("specialization, merged features", [&] {
        // A device asking the engine for device addresses (its own Vulkan 1.2 structure) and passing its own 1.2 and 1.3 structures too:
        // chained twice, Vulkan would refuse it; the engine merges them.
        VkPhysicalDeviceVulkan12Features v12{}; v12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES; v12.vulkanMemoryModel = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{}; v13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES; v13.maintenance4 = VK_TRUE;
        auto merged = FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetBufferDeviceAddress(true).AddExtensionStruct(&v12).AddExtensionStruct(&v13).Build(*instance);
        EXPECT(merged && merged->EnabledFeatures().bufferDeviceAddress);
        // A compute shader's constant: its default in one pipeline, 77 in another.
        const auto shader = WriteShader("special.comp", "#version 460\nlayout(local_size_x = 1) in;\nlayout(constant_id = 0) const uint K = 1u;\n"
                                                        "layout(set = 0, binding = 0) buffer B { uint v[]; } b;\nvoid main() { b.v[0] = K; }\n");
        auto layout = FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(*device);
        auto sets = FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(2).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(*device);
        EXPECT(layout && sets);
        FRG::Shaders::Specialization spec; spec.entries = {{0u, 0u, 4u}}; spec.data = {77u};
        auto plain = FRG::Pipelines::ComputePipelineBuilder().SetShader(shader).AddDescriptorSetLayout(*layout).Build(*device);
        auto special = FRG::Pipelines::ComputePipelineBuilder().SetShader(shader).SetSpecialization(spec).AddDescriptorSetLayout(*layout).Build(*device);
        EXPECT(plain && special);
        uint32_t results[2] = {0, 0};
        for (int i = 0; i < 2; ++i) {
            auto buf = FRG::Resources::BufferBuilder().SetSize(4).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
            auto set = sets->Allocate(*layout); EXPECT(buf && set);
            FRG::Descriptors::DescriptorWriter().WriteBuffer(0, buf->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(*device, *set);
            EXPECT(dispatchOnce(i ? *special : *plain, *set, nullptr, 0));
            results[i] = *static_cast<const uint32_t*>(buf->MappedData());
        }
        EXPECT(results[0] == 1u && results[1] == 77u);
        // The same through the graphics builder: a fragment shader's colour from its constant.
        const auto vert = WriteShader("spec.vert", "#version 460\nvoid main() { vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2); gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }\n");
        const auto frag = WriteShader("spec.frag", "#version 460\nlayout(constant_id = 0) const uint G = 0u;\nlayout(location = 0) out vec4 o;\nvoid main() { o = vec4(0.0, float(G) / 255.0, 0.0, 1.0); }\n");
        FRG::Shaders::Specialization green; green.entries = {{0u, 0u, 4u}}; green.data = {200u};
        auto gp = FRG::Pipelines::GraphicsPipelineBuilder().AddShader(vert).AddShader(frag).SetSpecialization(FRG::Shaders::ShaderStage::Fragment, green).SetCullMode(FRG::Pipelines::CullMode::None)
                      .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(*device);
        auto target = FRG::Resources::ImageBuilder().SetExtent(4, 4).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator);
        auto outb = FRG::Resources::BufferBuilder().SetSize(64).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*device, *allocator);
        EXPECT(gp && target && outb);
        EXPECT(FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer c) {
            FRG::Resources::TransitionImage(c, target->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo ca{}; ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = target->View(); ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri{}; ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {4, 4}}; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
            vkCmdBeginRendering(c, &ri); gp->Bind(c);
            const VkViewport vp{0, 0, 4, 4, 0, 1}; const VkRect2D sc{{0, 0}, {4, 4}}; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sc);
            vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c);
            FRG::Resources::TransitionImage(c, target->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            readImage(c, *target, *outb);
        }));
        const auto* px = static_cast<const uint8_t*>(outb->MappedData());
        EXPECT(px[0] == 0 && px[1] == 200 && px[2] == 0);
        return true;
    });

    // The swapchain: a real window on Windows, a headless surface elsewhere — or, with neither, a skipped area, said plainly.
    {
#ifdef _WIN32
        const char* platformSurface = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
#else
        const char* platformSurface = "VK_EXT_headless_surface";
#endif
        const auto offered = FRG::Devices::EnumerateInstanceExtensions();
        if (std::find(offered.begin(), offered.end(), std::string(platformSurface)) == offered.end()) {
            std::printf("  %-34s SKIPPED (%s is not offered here)\n", "swapchain, frames presented", platformSurface);
        } else Area("swapchain, frames presented", [&] {
            auto inst = FRG::Devices::InstanceBuilder().SetApplicationName("exerciser swapchain").AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME)
                            .AddRequiredExtension(platformSurface).Build();
            EXPECT(inst);
            VkSurfaceKHR raw = VK_NULL_HANDLE;
#ifdef _WIN32
            const HINSTANCE module = GetModuleHandleW(nullptr);
            WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = module; wc.lpszClassName = L"frg_exerciser";
            RegisterClassW(&wc);
            const HWND window = CreateWindowExW(0, L"frg_exerciser", L"frg exerciser", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 320, 240, nullptr, nullptr, module, nullptr);
            EXPECT(window);
            ShowWindow(window, SW_SHOWNOACTIVATE);
            VkWin32SurfaceCreateInfoKHR si{}; si.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR; si.hinstance = module; si.hwnd = window;
            EXPECT(vkCreateWin32SurfaceKHR(inst->Handle(), &si, nullptr, &raw) == VK_SUCCESS);
            const bool headless = false;
#else
            auto createHeadless = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(inst->Handle(), "vkCreateHeadlessSurfaceEXT"));
            EXPECT(createHeadless);
            VkHeadlessSurfaceCreateInfoEXT si{}; si.sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT;
            EXPECT(createHeadless(inst->Handle(), &si, nullptr, &raw) == VK_SUCCESS);
            const bool headless = true;
#endif
            bool ok = false;
            {
                auto surface = FRG::Presentation::Surface::Adopt(*inst, raw); EXPECT(surface && surface->Handle() == raw);
                auto dev = FRG::Devices::DeviceBuilder().SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME).Build(*inst); EXPECT(dev);
                auto alloc = FRG::GpuMemory::MemoryAllocator::Create(*dev); EXPECT(alloc);
                auto sc = FRG::Presentation::SwapchainBuilder().SetExtent(160, 120).SetFormat(VK_FORMAT_B8G8R8A8_UNORM).AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                              .Build(*dev, *alloc, *surface);
                EXPECT(sc && sc->ImageCount() >= 2u && sc->DepthFormat() != VK_FORMAT_UNDEFINED);
                auto readback = FRG::Resources::BufferBuilder().SetSize(4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(*dev, *alloc);
                EXPECT(readback);
                int presented = 0, recreated = 0;
                auto frames = [&](int count, bool copyOne) -> bool {
                    for (int i = 0; i < count; ++i) {
                        auto f = sc->BeginFrame();
                        if (!f && f.GetError().Code() == FRG::Core::ErrorCode::NotSupported) { if (!sc->Recreate(sc->Extent())) return false; ++recreated; continue; }
                        if (!f) return false;
                        const VkCommandBuffer c = f->commandBuffer;
                        FRG::Resources::TransitionImage(c, f->colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
                        VkRenderingAttachmentInfo ca{}; ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = f->colorView;
                        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                        ca.clearValue.color = {{0.0f, 1.0f, 0.0f, 1.0f}};
                        VkRenderingInfo ri{}; ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, f->extent}; ri.layerCount = 1;
                        ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
                        vkCmdBeginRendering(c, &ri); vkCmdEndRendering(c);
                        if (copyOne && i == 2) {
                            FRG::Resources::TransitionImage(c, f->colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                            VkBufferImageCopy cp{}; cp.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; cp.imageOffset = {5, 5, 0}; cp.imageExtent = {1, 1, 1};
                            vkCmdCopyImageToBuffer(c, f->colorImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback->Handle(), 1, &cp);
                            // back to where EndFrame expects it: EndFrame moves COLOR_ATTACHMENT_OPTIMAL to PRESENT_SRC_KHR itself
                            FRG::Resources::TransitionImage(c, f->colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
                        }
                        auto e = sc->EndFrame(*f);
                        if (!e && e.GetError().Code() == FRG::Core::ErrorCode::NotSupported) { if (!sc->Recreate(sc->Extent())) return false; ++recreated; }
                        else if (!e) return false;
                        ++presented;
                    }
                    return true;
                };
                EXPECT(frames(6, true) && presented >= 5);
                EXPECT(dev->WaitIdle());
                const auto* px = static_cast<const uint8_t*>(readback->MappedData());        // B8G8R8A8: green is the second byte
                EXPECT(px[0] == 0 && px[1] == 255 && px[2] == 0);
                EXPECT(sc->Recreate({96, 72}));
                if (headless) EXPECT(sc->Extent().width == 96 && sc->Extent().height == 72);  // a window dictates its own size
                EXPECT(frames(3, false));
                EXPECT(dev->WaitIdle());
                ok = true;
                (void)recreated;
            }
#ifdef _WIN32
            DestroyWindow(window);
#endif
            return ok;
        });
    }

    std::printf("\n  %s\n", g_failed ? "FAILED" : "ALL AREAS PASSED");
    pool.reset(); allocator.reset();
    return g_failed ? 1 : 0;
}
