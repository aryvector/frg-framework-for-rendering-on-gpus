#include "Pch.hpp"   // the standard library, for this module (frg/src/Framework/Pch.hpp)
#include <Framework/App.hpp>
#include <Framework/Steps.hpp>
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Presentation/Swapchain.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>
#if defined(FRG_HAS_GLFW)
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#endif

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;
using namespace FRG::Presentation;

namespace FRG::Framework
{
//@@ step 13
FRG_LOG_CATEGORY_FILE(Framework)

namespace
{
Error Logged(Error error)
{
    LogError() << LogCategory() << error << End();
    return error;
}
} // namespace

App::State::~State()
{
    if (device)
        static_cast<void>(device->WaitIdle());           // nothing below may go while the GPU still uses it
    capture.reset(); targets.clear(); offscreen.clear(); readyToPresent.clear(); acquired.clear(); swapchain.reset();
    fences.clear(); framePool.reset(); pool.reset(); allocator.reset(); device.reset(); surface.reset(); instance.reset();
#if defined(FRG_HAS_GLFW)
    if (window != nullptr)
    {
        glfwDestroyWindow(window);
        glfwTerminate();
    }
#endif
}

App::App(std::string name, std::string brief)
    : name_{std::move(name)}, brief_{std::move(brief)}, state_{std::make_unique<State>()}
{
}

namespace
{
// A bug, not a failure: the app asked for something CreateDevice makes before CreateDevice made it.
template <class T>
const T& Need(const std::optional<T>& made, const char* what)
{
    if (!made)
        AssertionFailed("CreateDevice succeeded", std::string(what) + " before CreateDevice succeeded");
    return *made;
}
} // namespace

const Devices::Instance& App::Instance() const { return Need(state_->instance, "Instance()"); }
const Devices::Device& App::Device() const { return Need(state_->device, "Device()"); }
MemoryAllocator& App::Allocator() { return const_cast<MemoryAllocator&>(Need(state_->allocator, "Allocator()")); }
Commands::CommandPool& App::SetupPool() { return const_cast<Commands::CommandPool&>(Need(state_->pool, "SetupPool()")); }
const DeviceFunctions& App::Functions() const { Need(state_->device, "Functions()"); return state_->functions; }
const DeviceFeatureSet& App::Features() const { return state_->features; }

std::span<const TargetImage> App::TargetImages() const
{
    if (state_->targets.empty())
        AssertionFailed("CreateDevice succeeded", "TargetImages() before CreateDevice succeeded");
    return state_->targets;
}

VkFormat App::TargetFormat() const { return TargetImages().front().Format(); }
VkExtent2D App::TargetExtent() const { return TargetImages().front().Extent(); }
uint32_t App::TargetWidth() const { return TargetExtent().width; }
uint32_t App::TargetHeight() const { return TargetExtent().height; }

VkViewport App::TargetViewport() const
{
    const VkExtent2D e = TargetExtent();
    return {0.f, 0.f, static_cast<float>(e.width), static_cast<float>(e.height), 0.f, 1.f};
}

VkRect2D App::TargetScissor() const { return {{0, 0}, TargetExtent()}; }

std::filesystem::path App::ShaderPath(std::string_view relative) const
{
    return appFolder_ / "Source" / std::filesystem::path(relative);
}

std::filesystem::path App::OutputFolder() const
{
    return standard_.outputFolder.empty() ? appFolder_ / "Output" : standard_.outputFolder;
}
//@@ end

//@@ step 14
Result<void> App::State::MakeInstance(const App& app)
{
    const StandardOptions& o = app.standard_;
    // Synchronization validation is a feature of the validation layer, turned on through two structures it reads.
    static VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    static VkValidationFeaturesEXT validation{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT, nullptr, 1u, &sync, 0u, nullptr};
    static const VkBool32 on = VK_TRUE;
    static const VkLayerSettingEXT shaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                  VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on};
    static VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u, &shaderAccesses};
    InstanceBuilder builder;
    builder.SetApplicationName(app.name_).SetValidation(o.validation);
    if (o.validation && o.syncValidation)
        builder.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&validation).AddExtensionStruct(&settings);
    if (o.headlessSurface)
        builder.AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension("VK_EXT_headless_surface");
    else if (o.window)
    {
#if defined(FRG_HAS_GLFW)
        if (!glfwInit())
            return Logged(Error{ErrorCode::NotSupported, "GLFW could not start: is there a display?"});
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);                     // Vulkan draws; GLFW only opens the window
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);                       // fixed size: the targets live as long as the app
        window = glfwCreateWindow(static_cast<int>(o.width), static_cast<int>(o.height), app.name_.c_str(), nullptr, nullptr);
        if (window == nullptr)
            return Logged(Error{ErrorCode::NotSupported, "GLFW could not open a window"});
        uint32_t count = 0u;
        const char** names = glfwGetRequiredInstanceExtensions(&count);
        for (uint32_t i = 0; i < count; ++i)
            builder.AddRequiredExtension(names[i]);
#else
        return Logged(Error{ErrorCode::NotSupported, "this build has no window support: it was built without GLFW "
                                                     "(RunApps.bat NNx window, or RunProject.bat NAME window, "
                                                     "builds one with it)"});
#endif
    }
    auto made = builder.Build();
    if (!made)
        return made.GetError();                           // Build logged it
    instance.emplace(std::move(made).Value());
    return Ok();
}

Result<void> App::State::MakeSurface(const App& app)
{
    const StandardOptions& o = app.standard_;
    if (!o.window && !o.headlessSurface)
        return Ok();                                      // offscreen: no surface
    VkSurfaceKHR raw = VK_NULL_HANDLE;
    if (o.headlessSurface)
    {
        auto create = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(instance->Handle(), "vkCreateHeadlessSurfaceEXT"));
        const VkHeadlessSurfaceCreateInfoEXT info{VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT, nullptr, 0u};
        if (create == nullptr || create(instance->Handle(), &info, nullptr, &raw) != VK_SUCCESS)
            return Logged(Error{ErrorCode::NotSupported, "vkCreateHeadlessSurfaceEXT failed"});
    }
#if defined(FRG_HAS_GLFW)
    else if (glfwCreateWindowSurface(instance->Handle(), window, nullptr, &raw) != VK_SUCCESS)
        return Logged(Error{ErrorCode::NotSupported, "glfwCreateWindowSurface failed"});
#endif
    auto adopted = Surface::Adopt(*instance, raw);
    if (!adopted)
        return adopted.GetError();
    surface.emplace(std::move(adopted).Value());
    features.RequireExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);   // a GPU that cannot make a swapchain will not do
    return Ok();
}
//@@ end

//@@ step 15
namespace
{
bool NameContains(std::string_view name, std::string_view part)
{
    auto lower = [](std::string_view s) {
        std::string out(s);
        for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return out;
    };
    return lower(name).find(lower(part)) != std::string::npos;
}
} // namespace

Result<void> App::State::ChooseGpu(const App& app)
{
    const std::string& asked = app.standard_.gpu;
    const std::vector<VkPhysicalDevice> gpus = instance->EnumeratePhysicalDevices();
    std::vector<DeviceDescription> described;
    for (VkPhysicalDevice g : gpus)
        described.push_back(DescribePhysicalDevice(g, surface ? surface->Handle() : VK_NULL_HANDLE));
    if (!asked.empty())                                   // --gpu: by index, or by part of the name
    {
        const bool index = std::all_of(asked.begin(), asked.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; });
        for (size_t i = 0; i < gpus.size() && gpu == VK_NULL_HANDLE; ++i)
            if (index ? std::to_string(i) == asked : NameContains(described[i].name, asked))
                gpu = gpus[i];
        if (gpu != VK_NULL_HANDLE)
            return Ok();
        std::string list;
        for (size_t i = 0; i < described.size(); ++i)
            list += (list.empty() ? "" : ", ") + std::to_string(i) + ": " + described[i].name;
        return Logged(Error{ErrorCode::NoSuitableDevice, "no GPU matches --gpu " + asked + "; the GPUs: " + list});
    }
    // Otherwise the best of those that have everything the app requires (Lesson 06's selection, Lesson 10's Missing).
    DeviceRequirements requirements;
    requirements.needsPresent = surface.has_value();
    requirements.needsCompute = features.NeedsCompute();
    requirements.requiredExtensions = features.RequiredExtensions();
    std::vector<DeviceDescription> able;
    std::string why;
    for (size_t i = 0; i < gpus.size(); ++i)
    {
        const std::vector<std::string> missing = features.Missing(gpus[i]);
        if (missing.empty())
        {
            able.push_back(described[i]);
            continue;
        }
        std::string lacks;
        for (const std::string& m : missing) lacks += (lacks.empty() ? "" : ", ") + m;
        why += "\n" + described[i].name + ": lacks " + lacks;
    }
    const std::optional<size_t> best = SelectBestDevice(able, requirements);
    if (!best)
        return Logged(Error{ErrorCode::NoSuitableDevice, "no GPU has everything this app needs:" + why +
                                                          (able.empty() ? "" : "\n" + DescribeRejections(able, requirements))});
    gpu = able[*best].handle;
    return Ok();
}

Result<void> App::State::MakeDevice(const App& app)
{
    DeviceBuilder builder;
    builder.SetPresentRequired(surface.has_value());
    if (surface)
        builder.SetSurface(surface->Handle());
    if (auto applied = features.ApplyTo(builder, gpu); !applied)
        return applied.GetError();
    auto made = builder.Build(*instance);
    if (!made)
        return made.GetError();
    device.emplace(std::move(made).Value());
    functions = DeviceFunctions::Load(device->Handle());
    // Buffers with device addresses need memory allocated for them: the allocator follows the features asked for.
    const bool addresses = features.IsEnabled(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress) ||
                           features.IsEnabled(&VkPhysicalDeviceBufferDeviceAddressFeatures::bufferDeviceAddress);
    auto memory = AllocatorBuilder().SetDeviceAddresses(addresses).Build(*device);
    if (!memory)
        return memory.GetError();
    allocator.emplace(std::move(memory).Value());
    static_cast<void>(app);
    return Ok();
}
//@@ end

//@@ step 16
Result<void> App::State::MakeFrameResources(const App& app)
{
    CommandPoolDesc desc;
    desc.queueFamily = device->GraphicsQueue().FamilyIndex();
    desc.debugName = app.name_ + " setup";
    auto setupPool = Commands::CommandPool::Create(*device, desc);
    if (!setupPool)
        return setupPool.GetError();
    pool.emplace(std::move(setupPool).Value());
    desc.debugName = app.name_ + " frames";
    auto frames = Commands::CommandPool::Create(*device, desc);   // RESET_COMMAND_BUFFER, the default: a slot's buffer is reset when the slot is reused
    if (!frames)
        return frames.GetError();
    framePool.emplace(std::move(frames).Value());
    for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)  // one command buffer and one fence per slot
    {
        auto commands = framePool->AllocatePrimary();
        if (!commands)
            return commands.GetError();
        frameCommands.push_back(*commands);
        FenceDesc fenceDesc;
        fenceDesc.signalled = true;                       // a wait on a slot no frame has used yet returns at once
        fenceDesc.debugName = app.name_ + " frame" + (app.framesInFlight_ > 1u ? " slot " + std::to_string(slot) : "");
        auto made = Fence::Create(*device, fenceDesc);
        if (!made)
            return made.GetError();
        fences.push_back(std::move(made).Value());
    }
    return Ok();
}

Result<void> App::State::MakeTargets(const App& app)
{
    // What each kind of target is made for, said once: the builder is asked for it, and the TargetImage reports it.
    // A swapchain's images are also a colour attachment: SwapchainBuilder ORs that in.
    const VkImageUsageFlags kSwapchainUsage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    const VkImageUsageFlags kOffscreenUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT |
                                              VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                              VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    const StandardOptions& o = app.standard_;
    if (surface)
    {
        auto made = SwapchainBuilder()
                        .SetExtent(o.width, o.height)
                        .SetFormat(VK_FORMAT_B8G8R8A8_UNORM)
                        .SetDepth(false)
                        .AddUsage(kSwapchainUsage)
                        .SetDebugName(app.name_)
                        .Build(*device, *allocator, *surface);
        if (!made)
            return made.GetError();
        swapchain.emplace(std::move(made).Value());
        const auto images = swapchain->Images();
        for (uint32_t i = 0; i < images.size(); ++i)
            targets.emplace_back(images[i].Handle(), images[i].View(), images[i].Format(), images[i].Extent(), i,
                                 VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | kSwapchainUsage);
        for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)
        {
            auto semaphore = Semaphore::Create(*device);  // per slot: an acquire signals it, the slot's submit waits on it
            if (!semaphore)
                return semaphore.GetError();
            acquired.push_back(std::move(semaphore).Value());
        }
        for (size_t i = 0; i < targets.size(); ++i)
        {
            auto ready = Semaphore::Create(*device);
            if (!ready)
                return ready.GetError();
            readyToPresent.push_back(std::move(ready).Value());
        }
    }
    else
    {
        // One per slot: two frames in flight writing one image would race (Lesson 37, Step 3).
        for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)
        {
            auto made = ImageBuilder()
                            .SetExtent(o.width, o.height)
                            .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                            .AddUsage(kOffscreenUsage)
                            .SetDebugName(app.name_ + " target" + (app.framesInFlight_ > 1u ? " " + std::to_string(slot) : ""))
                            .Build(*device, *allocator);
            if (!made)
                return made.GetError();
            offscreen.push_back(std::move(made).Value());
        }
        for (uint32_t slot = 0u; slot < app.framesInFlight_; ++slot)   // after the loop: the vector no longer moves
            targets.emplace_back(offscreen[slot].Handle(), offscreen[slot].View(), offscreen[slot].Format(),
                                 offscreen[slot].Extent(), slot, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, kOffscreenUsage);
    }
    const VkExtent2D e = targets.front().Extent();
    auto buffer = BufferBuilder()
                      .SetSize(VkDeviceSize{e.width} * e.height * 4u)
                      .AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                      .SetMemory(MemoryUsage::HostCached)
                      .SetDebugName(app.name_ + " capture")
                      .Build(*device, *allocator);
    if (!buffer)
        return buffer.GetError();
    capture.emplace(std::move(buffer).Value());
    return Ok();
}

Result<void> App::CreateDevice(DeviceFeatureSet features)
{
    State& s = *state_;
    if (s.device)
        return Logged(Error{ErrorCode::InvalidArgument, "CreateDevice called twice: an app has one device"});
    s.features = std::move(features);
    auto made = RunSteps("CreateDevice", {
        {"instance", [&] { return s.MakeInstance(*this); }},
        {"surface", [&] { return s.MakeSurface(*this); }},
        {"gpu", [&] { return s.ChooseGpu(*this); }},
        {"device", [&] { return s.MakeDevice(*this); }},
        {"frame resources", [&] { return s.MakeFrameResources(*this); }},
        {"targets", [&] { return s.MakeTargets(*this); }},
    });
    if (!made)
        return made;
    const VkExtent2D e = s.targets.front().Extent();
    LogInfo() << LogCategory() << name_ << " runs on " << s.device->Properties().deviceName << ", target " << e.width
              << " x " << e.height << (s.surface ? (standard_.headlessSurface ? ", headless surface" : ", window") : ", offscreen")
              << End();
    return Ok();
}
//@@ end
} // namespace FRG::Framework
