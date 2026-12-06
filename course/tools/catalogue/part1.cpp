// Part 1 catalogue — what the engine can do after Part 1.
//
// Every example here is compiled against the engine's headers by tools/make_catalogues.py --check, so the
// catalogue page can never show a call that does not exist. Each @component block becomes one entry on the
// page: its description, and the lines between [show] and [/show], dedented.
#include "../../frg/src/Core/Macros.hpp"   // the engine's macros, for the entries that show them: no app sees them
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Core/Result.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <Core/UniqueHandle.hpp>

#include <cstddef>
#include <memory>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
struct Vertex { float position[3]; float normal[3]; float uv[2]; };
struct CullParameters { float planes[6][4]; uint32_t count; };

/// @component UniqueHandle
/// @lesson 1
/// @header Core/UniqueHandle.hpp
/// @what Owns one Vulkan handle and destroys it exactly once, when it goes out of scope. It moves and never copies, so
/// @what ownership is always in one place — every engine object is built from it, which is why nothing leaks and
/// @what nothing is destroyed twice.
// [show]
struct FenceDeleter
{
    VkDevice device;
    void operator()(VkFence fence) const noexcept
    {
        vkDestroyFence(device, fence, nullptr);
    }
};
// [/show]
void UniqueHandleExample(VkDevice device, VkFence created)
{
    // [show]
    UniqueHandle<VkFence, FenceDeleter> fence(created, FenceDeleter{device});
    // ownership moves; fence is now empty
    UniqueHandle<VkFence, FenceDeleter> owner = std::move(fence);
    const VkFence handle = owner.Get();
    vkResetFences(device, 1u, &handle);
    // [/show]
}   // owner destroys the fence here, once

/// @component Log
/// @lesson 5
/// @header Core/Log.hpp
/// @what One way to report anything, from anywhere. A class names its category once; every message records its file
/// @what and line without being told; levels hide what does not matter today, per category; sinks send the lines to
/// @what the console, a file, or a window. The validation layer's messages arrive here too.
class Renderer final
{
    FRG_LOG_CATEGORY(Renderer)
public:
    void Report(int frame, double milliseconds) const
    {
        // [show]
        LogInfo() << LogCategory() << "Frame " << frame
                  << " took " << milliseconds << " ms" << End();
        LogWarning() << LogCategory("Memory") << "Heap 0 is 91% full" << End();
        // [/show]
    }
};
void LogSettingsExample()
{
    // [show]
    Log::SetLevel(LogLevel::Warning);           // hide Debug and Info...
    Log::SetLevel("Memory", LogLevel::Debug);   // ...but not for the allocator
    Log::AddSink(std::make_shared<FileSink>("run.log"));
    // [/show]
}

/// @component FRG_ASSERT
/// @lesson 5
/// @header src/Core/Macros.hpp
/// @what Inside the engine (an app never sees the engine's macros). For bugs, not failures: a condition that must never be false. It logs the condition as Critical at its own line and
/// @what stops there, before the damage travels; a test installs a handler that returns instead, so it can check it fired.
void AssertExample(uint32_t index, uint32_t count)
{
    // [show]
    FRG_ASSERT(index < count, "bindless index past the end");
    // CRITICAL  Assert  Assertion failed: index < count — bindless index past the end
    // [/show]
}

/// @component InstanceBuilder
/// @lesson 5
/// @header Devices/Instance.hpp
/// @what The Vulkan instance, described setting by setting: the application, the version it needs, the extensions and
/// @what layers it requires or would like, validation on or off, and structures of your own chained in. Creation logs
/// @what the version it negotiated and what it enabled.
Result<void> InstanceExample()
{
    // [show]
    auto instance = InstanceBuilder()
        .SetApplicationName("Shadows").SetApplicationVersion(1, 0, 0)
        .AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME)
        .SetValidation(true)
        .Build();
    if (!instance) return instance.GetError();        // already logged
    // [/show]
    return {};
}

/// @component DeviceBuilder
/// @lesson 6
/// @header Devices/Device.hpp
/// @what Chooses a GPU and creates the device. A required extension is both a condition for choosing a GPU and an
/// @what extension to enable, so the two cannot disagree; if no GPU qualifies, the error names every GPU and what it
/// @what lacked. Name a GPU or a queue family yourself and it is used as given.
Result<void> DeviceExample(const Instance& instance, VkSurfaceKHR surface)
{
    // [show]
    auto device = DeviceBuilder()
        .SetSurface(surface)
        .AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME)
        .SetBufferDeviceAddress(true)
        .Build(instance);
    if (!device) return device.GetError();
    // [/show]
    return {};
}

/// @component Extension structures
/// @lesson 6
/// @header Devices/FeatureChain.hpp
/// @what Vulkan extends a create-info by chaining structures through pNext. Every builder takes structures of yours with
/// @what AddExtensionStruct — a feature the engine has no setter for, say — refusing the same type twice, and links them
/// @what into the chain it builds.
Result<void> ExtensionExample(const Instance& instance)
{
    // [show]
    VkPhysicalDeviceRayQueryFeaturesKHR rayQuery{};
    rayQuery.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
    rayQuery.rayQuery = VK_TRUE;

    auto device = DeviceBuilder()
        .AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
        .AddExtensionStruct(&rayQuery)          // chained into the create-info for you
        .Build(instance);
    // [/show]
    if (!device) return device.GetError();
    return {};
}

/// @component Result and error chains
/// @lesson 10
/// @header Core/Result.hpp
/// @what A value or an error, never both. An error records where it was made; each caller it passes through can say what
/// @what it was attempting, so the log shows the whole story outermost first. A failed step is handed back with one
/// @what `if`; Context adds what the caller was doing, with its line.
Result<ShaderCode> LoadLitShader()
{
    // [show]
    auto code = LoadShaderCode("shaders/lit.frag");
    if (!code) return code.GetError().Context("loading the lit shader");
    return code;
    // [/show]
}
Result<void> BuildMaterial()
{
    // [show]
    auto shader = LoadLitShader();
    if (!shader) return shader.GetError().Context("building the lit material");
    // The log, outermost first (the shape only; each line also names its file and line,
    // as in Lesson 10's run, Step 4):
    // building the lit material
    // <- loading the lit shader
    // <- ShaderCompileFailed: ...
    // [/show]
    return {};
}

/// @component FRG_CHECK
/// @lesson 10
/// @header src/Core/Macros.hpp
/// @what Inside the engine (an app never sees the engine's macros: it uses Core::Call, below), FRG_CHECK turns a failed Vulkan call into an error naming the call and its result — and fails
/// @what a call the validation layer objected to, even when Vulkan returned success.
Result<VkFence> MakeFence(VkDevice device)
{
    // [show]
    VkFenceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    VkFence fence = VK_NULL_HANDLE;
    FRG_CHECK(vkCreateFence(device, &info, nullptr, &fence));
    return fence;
    // [/show]
}

/// @component Core::Call
/// @lesson 10
/// @header Core/Result.hpp
/// @what What an app writes where the engine writes FRG_CHECK: the Vulkan call as a lambda, with its name. A negative
/// @what result, or an error the validation layer reported during the call, comes back as an error; a positive result
/// @what is not a failure.
Result<VkFence> MakeFenceInAnApp(VkDevice device)
{
    // [show]
    VkFenceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    VkFence fence = VK_NULL_HANDLE;
    Result<void> made = Call("vkCreateFence",
                             [&] { return vkCreateFence(device, &info, nullptr, &fence); });
    if (!made) return made.GetError();
    return fence;
    // [/show]
}

/// @component Arguments
/// @lesson 10
/// @header Core/Arguments.hpp
/// @what Every app's command line, declared once: typed options, flags, choices, lists and positionals, with defaults,
/// @what ranges and environment variables. Parsing is strict, mistakes are named with a suggestion, --help is generated,
/// @what and the log records a line that reproduces the run.
int ArgumentsExample(int argc, char** argv)
{
    // [show]
    const auto args = Arguments("shadows", "Traced shadows")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png"))
            .SetShortName('o')
        .AddOption("frames", "How many frames to render", 1).SetRange(1, 1000)
        .AddChoice("mistake", "Draw with a planted mistake",
                   {"none", "stage", "access"}, "none")
        .ParseOrExit(argc, argv);

    const int frames = args.Get<int>("frames");
    // [/show]
    return frames;
}

/// @component AllocatorBuilder
/// @lesson 11
/// @header GpuMemory/MemoryAllocator.hpp
/// @what Suballocates device memory from blocks it owns, merging freed ranges so memory stays usable. Set the block size,
/// @what and whether memory can back buffers with device addresses — which ray tracing needs from Lesson 114.
Result<void> AllocatorExample(const Device& device)
{
    // [show]
    auto allocator = AllocatorBuilder()
        .SetBlockSize(64u << 20)
        .SetDeviceAddresses(true)
        .Build(device);
    // [/show]
    if (!allocator) return allocator.GetError();
    return {};
}

/// @component BufferBuilder
/// @lesson 15
/// @header Resources/Buffer.hpp
/// @what A buffer described completely — size, usage, memory, a name for the debugger, flags, sharing between queue
/// @what families, structures of yours — and created with its memory bound.
Result<void> BufferExample(const Device& device, MemoryAllocator& allocator, VkDeviceSize bytes)
{
    // [show]
    auto vertices = BufferBuilder()
        .SetSize(bytes)
        .AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
        .AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
        .SetMemory(MemoryUsage::DeviceLocal)
        .SetDebugName("vertices")
        .Build(device, allocator);
    // [/show]
    if (!vertices) return vertices.GetError();
    return {};
}

/// @component Uploads
/// @lesson 15
/// @header Resources/Buffer.hpp
/// @what How data reaches a buffer: straight through a mapping when the memory is visible, through a staging copy when it
/// @what is not — decided from named facts — and a staging ring that reuses its memory once the GPU is done with a frame.
UploadPath UploadExample(StagingRing& ring, VkDeviceSize bytes)
{
    // [show]
    const UploadPath path = ChooseUploadPath({.hostVisible = false, .bufferSize = 1u << 20,
                                              .byteCount = bytes, .offset = 0u,
                                              .canTransfer = true});
    if (path == UploadPath::Staging) {
        // room in this frame's slice of the ring, or nothing if it is full
        const auto offset = ring.Allocate(bytes, 256u);
        // ... copy into the ring at *offset, then vkCmdCopyBuffer to the destination
        (void)offset;
    }
    ring.EndFrame();
    // [/show]
    return path;
}

/// @component SPIR-V reflection
/// @lesson 17
/// @header Shaders/SpirvReflection.hpp
/// @what Reads a compiled shader's interface — its inputs and outputs, its descriptor bindings, its push-constant size —
/// @what so layouts are built from the shader rather than typed again by hand, and a mismatch between stages is caught.
Result<void> ReflectionExample()
{
    // [show]
    auto code = LoadShaderCode("shaders/lit.frag");
    if (!code) return code.GetError();
    auto reflected = ReflectSpirv(code->spirv);
    if (!reflected) return reflected.GetError();
    for (const ReflectedBinding& b : reflected->bindings)
        LogInfo() << LogCategoryName{"Reflection"} << "set " << b.set
                  << ", binding " << b.binding << ": " << b.name << End();
    // [/show]
    return {};
}

/// @component Shader loading
/// @lesson 21
/// @header Shaders/ShaderModule.hpp
/// @what A shader from its path: a .spv loaded and checked, GLSL compiled on the spot with shaderc — the stage from the
/// @what extension, defines for variants, #include beside the file. Errors name the file and line in full.
Result<void> ShaderExample()
{
    // [show]
    const ShaderDefine shadows[] = {{"SHADOWS", "1"}};
    auto code = LoadShaderCode("shaders/lit.frag", shadows);
    if (!code) return code.GetError();
    // Fragment shader compiled: C:/dev/demo/shaders/lit.frag (2,016 bytes, 3.9 ms)
    // [/show]
    return {};
}

/// @component GraphicsPipelineBuilder
/// @lesson 21
/// @header Pipelines/GraphicsPipelineBuilder.hpp
/// @what Every setting of a graphics pipeline, named for what it does. Shaders by path are compiled when it is built;
/// @what Vulkan's own state structures, your own layout, flags and chained structures are accepted when the setters run
/// @what out; problems are listed before anything is created.
Result<void> GraphicsPipelineExample(const Device& device, VkFormat swapchainFormat, VkDescriptorSetLayout sceneLayout)
{
    // [show]
    auto pipeline = GraphicsPipelineBuilder()
        .AddShader("shaders/lit.vert")
        .AddShader("shaders/lit.frag")
        .AddVertexBinding(0u, sizeof(Vertex))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position))
        .AddColorAttachment(swapchainFormat)
        .SetDepthFormat(VK_FORMAT_D32_SFLOAT)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetCullMode(CullMode::Back)
        .AddDescriptorSetLayout(sceneLayout)
        .Build(device);
    // Pipeline built: 2 stages, 1 colour attachment, depth test LESS (7.6 ms)
    // [/show]
    if (!pipeline) return pipeline.GetError();
    return {};
}

/// @component ComputePipelineBuilder
/// @lesson 21
/// @header Pipelines/GraphicsPipelineBuilder.hpp
/// @what The compute equivalent: one shader — a path, code or a module — its layout pieces, flags and structures of yours.
/// @what It builds the same Pipeline type, bound the same way.
Result<void> ComputePipelineExample(const Device& device, VkDescriptorSetLayout sceneLayout)
{
    // [show]
    auto cull = ComputePipelineBuilder()
        .SetShader("shaders/cull.comp")
        .AddDescriptorSetLayout(sceneLayout)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(CullParameters))
        .Build(device);
    // [/show]
    if (!cull) return cull.GetError();
    return {};
}
