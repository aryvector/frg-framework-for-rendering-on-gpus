//@@ step 13
#include "Fireflies.hpp"

#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
//@@ step 15
#include <Core/Log.hpp>
//@@ step 13
#include <Framework/Steps.hpp>
//@@ step 14
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kCount = 48u;
constexpr uint32_t kNight = 0x03050Bu;
//@@ step 16
constexpr uint32_t kMarker = 0xFF2BD6u;
//@@ step 13
constexpr std::array<glm::vec3, 4> kPalette{{{1.00f, 0.85f, 0.30f}, {0.70f, 1.00f, 0.35f},
                                             {1.00f, 0.60f, 0.20f}, {0.45f, 0.95f, 1.00f}}};
static_assert(sizeof(Fireflies::Firefly) == 32u, "the shader's Firefly is 32 bytes");
//@@ step 14 until 16
static_assert(sizeof(Fireflies::Push) == 16u, "the shader's push block is 16 bytes");
//@@ step 16
static_assert(sizeof(Fireflies::Push) == 24u, "the shader's push block is 24 bytes");
//@@ step 15

// The layer reads its settings from the environment when the instance is made.
void SetEnvironment(const char* name, const char* value)
{
#if defined(_WIN32)
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}
//@@ step 16

VkClearRect Rect(int32_t x, int32_t y, uint32_t w, uint32_t h) { return {{{x, y}, {w, h}}, 0u, 1u}; }
//@@ step 13
} // namespace

Fireflies::Fireflies() : App("Fireflies", "A night meadow whose shader reports its own hot pixels with debugPrintfEXT")
{
    AddOption("seed", "Which meadow: where the fireflies sit", seed_);
//@@ step 16
    AddOption("guard", "Keep the squared distance away from 0: the fix the reports point to", guard_);
//@@ step 13
}
//@@ step 15

VKAPI_ATTR VkBool32 VKAPI_CALL Fireflies::Heard(VkDebugUtilsMessageSeverityFlagBitsEXT,
                                                VkDebugUtilsMessageTypeFlagsEXT,
                                                const VkDebugUtilsMessengerCallbackDataEXT* data, void* user)
{
    // The shader's line follows the layer's own words; whatever else the layer says at this severity is not ours.
    const char* line = data != nullptr && data->pMessage != nullptr ? std::strstr(data->pMessage, "hot pixel (") : nullptr;
    Report r{};
    if (line != nullptr && user != nullptr &&
        std::sscanf(line, "hot pixel (%d, %d): firefly %u, r2 = %f", &r.x, &r.y, &r.firefly, &r.r2) == 4)
        static_cast<Fireflies*>(user)->heard_.push_back(r);
    return VK_FALSE;   // never stop the call the layer was in
}
//@@ step 13

Result<void> Fireflies::Setup()
{
    return RunSteps("Setup", {
//@@ step 15
        {"printf", [&] {
             // Before the instance, which CreateDevice makes: the layer reads this as it is made.
             SetEnvironment("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT");
             return Ok();
         }},
//@@ step 13
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceFeatures::shaderInt64);
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"messenger", [&] { return MakeMessenger(); }},
//@@ step 13
        {"fireflies", [&] { return MakeFireflies(); }},
//@@ step 14
        {"meadow", [&] { return MakeMeadow(); }},
//@@ step 13
    });
}
//@@ step 15

Result<void> Fireflies::MakeMessenger()
{
    if (!Instance().HasExtension(VK_EXT_DEBUG_UTILS_EXTENSION_NAME))
    {
        LogWarning() << LogCategory() << "validation is off: nothing the shader prints will be heard" << End();
        return Ok();
    }
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(Instance().Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create == nullptr)
        return Failed(ErrorCode::NotSupported, "vkCreateDebugUtilsMessengerEXT was not found");
    VkDebugUtilsMessengerCreateInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;   // what the layer sends a shader's lines at
    info.messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    info.pfnUserCallback = &Fireflies::Heard;
    info.pUserData       = this;                                           // the app does not move: Run holds it
    const VkResult made = create(Instance().Handle(), &info, nullptr, &messenger_);
    if (made != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreateDebugUtilsMessengerEXT", made);
    return Ok();
}

Result<void> Fireflies::Cleanup()
{
    if (messenger_ != VK_NULL_HANDLE)
    {
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(Instance().Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (destroy != nullptr)
            destroy(Instance().Handle(), messenger_, nullptr);
        messenger_ = VK_NULL_HANDLE;
    }
    return Ok();
}
//@@ step 13

Result<void> Fireflies::MakeFireflies()
{
    // Places on a quarter-pixel grid: about one in sixteen lands on a pixel's centre.
    Common::CpuRandom random(seed_);
    std::array<Firefly, kCount> all{};
    for (uint32_t k = 0; k < kCount; ++k)
    {
        const float x = 24.f + 0.25f * static_cast<float>(random.Below(1856u));
        const float y = 24.f + 0.25f * static_cast<float>(random.Below(1856u));
        const glm::vec3 colour = kPalette[random.Below(4u)];
        const float power = 30.f + 10.f * static_cast<float>(random.Below(8u));
        all[k] = {{x, y}, power, 0.37f * static_cast<float>(k), colour, 0.f};
    }
    if (auto made = Resources::BufferBuilder()
                        .SetSize(sizeof(all) + 15u)   // room to start the fireflies on a multiple of 16
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("fireflies")
                        .Build(Device(), Allocator())
                        .MoveInto(fireflies_);
        !made)
        return made;
    // The shader reads the fireflies as 16-byte aligned, and the buffer's own address need not be: they start at the
    // first multiple of 16 in it, at most 15 bytes in.
    VkDeviceAddress first = 0u;
    if (auto asked = fireflies_->DeviceAddress().MoveInto(first); !asked)
        return asked;
    address_ = (first + 15u) / 16u * 16u;
    return fireflies_->Write(std::as_bytes(std::span(all)), address_ - first);
}
//@@ step 14

Result<void> Fireflies::MakeMeadow()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/meadow.vert"))
        .AddShader(ShaderPath("Shaders/meadow.frag"))
        .SetColorFormat(TargetFormat())
        .SetCullMode(Pipelines::CullMode::None)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Push))
        .Build(Device())
        .MoveInto(meadow_);
}
//@@ step 13

Result<void> Fireflies::ExecuteIteration(Frame& frame)
{
//@@ step 15
    // What the shader printed in the frame before reached Heard while the framework waited for that frame.
    if (heard_ != marked_)   // said when it changes, not every frame
        for (const Report& r : heard_)
            LogInfo() << LogCategory() << "the shader printed: hot pixel (" << r.x << ", " << r.y << "): firefly "
                      << r.firefly << ", r2 = " << r.r2 << End();
    marked_ = std::move(heard_);
    heard_.clear();

//@@ step 13
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kNight).AsClearValue();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 14
    frame.SetViewportAndScissor(cb);
//@@ step 14 until 16
    const Push push{address_, kCount, static_cast<float>(frame.Index())};
//@@ step 16
    const Push push{address_, kCount, static_cast<float>(frame.Index()), guard_ ? 1u : 0u};
//@@ step 14
    meadow_->Bind(cb);
    vkCmdPushConstants(cb, meadow_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(push), &push);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 16

    // A frame of 17 x 17 pixels, 2 thick, around each pixel the frame before reported.
    const VkClearAttachment paint{VK_IMAGE_ASPECT_COLOR_BIT, 0u, Common::Colour::FromHex(kMarker).AsClearValue()};
    for (const Report& r : marked_)
    {
        if (r.x < 8 || r.y < 8 || r.x + 8 >= static_cast<int>(TargetWidth()) || r.y + 8 >= static_cast<int>(TargetHeight()))
            continue;   // a frame that would leave the target is not drawn
        const std::array<VkClearRect, 4> sides{Rect(r.x - 8, r.y - 8, 17u, 2u), Rect(r.x - 8, r.y + 7, 17u, 2u),
                                               Rect(r.x - 8, r.y - 6, 2u, 13u), Rect(r.x + 7, r.y - 6, 2u, 13u)};
        vkCmdClearAttachments(cb, 1u, &paint, static_cast<uint32_t>(sides.size()), sides.data());
    }
//@@ step 13
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
