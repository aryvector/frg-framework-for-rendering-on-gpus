// Lessons 15, 26 and 36: how many Error records one failure leaves, through Buffer::Create, Image::Create and
// Swapchain::Create, built against the reference engine (Lesson 15's logonce.py builds it and runs the buffer case).
//   logonce buffer | image | swapchain
// The rule: an error is logged once, where it is found; a caller that gets an error already logged adds a frame
// (Error::Context) and returns it. Each case prints the Error records the failure left (category, then the message's
// first line, without its file and line), and the error returned, with its frames.
// A failure is forced by interposing the Vulkan call at link time: this program defines vkAllocateMemory and the others
// below, and the engine's calls resolve to these definitions, not to the loader's. Each returns
// VK_ERROR_OUT_OF_DEVICE_MEMORY, a result every one of these calls may return, when g_fail names it, and otherwise calls
// the loader's own function (GetProcAddress on vulkan-1.dll, the loader; dlsym on libvulkan.so.1): everything else runs on the real device.
// Forced, the failure comes at the same call on every run, whatever the machine's memory.
// No validation layer: a failure forced here never reaches a driver or a layer, and the count is the engine's alone.
// The swapchain case asks for a headless surface (VK_EXT_headless_surface). The course's Windows machine offers none
// (3 December 2026: "no instance: required instance extensions missing: VK_EXT_headless_surface"), so that case does
// not run there. The buffer and image cases ask for no surface.
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Instance.hpp>
#include <Devices/Device.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Presentation/Swapchain.hpp>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Presentation;

namespace
{
const char* g_fail = "";                 // the Vulkan call to fail, every time it is called; "" fails none
std::shared_ptr<MemorySink> g_sink;
template <typename F> F Real(const char* name)
{
#ifdef _WIN32
    return reinterpret_cast<F>(GetProcAddress(GetModuleHandleA("vulkan-1.dll"), name));
#else
    return reinterpret_cast<F>(dlsym(dlopen("libvulkan.so.1", RTLD_NOW), name));
#endif
}
bool Failing(const char* name) { return std::strcmp(g_fail, name) == 0; }
} // namespace

extern "C" {
VKAPI_ATTR VkResult VKAPI_CALL vkAllocateMemory(VkDevice d, const VkMemoryAllocateInfo* i, const VkAllocationCallbacks* a,
                                                VkDeviceMemory* m)
{
    if (Failing("vkAllocateMemory")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkAllocateMemory>("vkAllocateMemory"); return f(d, i, a, m);
}
VKAPI_ATTR VkResult VKAPI_CALL vkBindBufferMemory(VkDevice d, VkBuffer b, VkDeviceMemory m, VkDeviceSize o)
{
    if (Failing("vkBindBufferMemory")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkBindBufferMemory>("vkBindBufferMemory"); return f(d, b, m, o);
}
VKAPI_ATTR VkResult VKAPI_CALL vkBindImageMemory(VkDevice d, VkImage im, VkDeviceMemory m, VkDeviceSize o)
{
    if (Failing("vkBindImageMemory")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkBindImageMemory>("vkBindImageMemory"); return f(d, im, m, o);
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateImageView(VkDevice d, const VkImageViewCreateInfo* i, const VkAllocationCallbacks* a,
                                                 VkImageView* v)
{
    if (Failing("vkCreateImageView")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkCreateImageView>("vkCreateImageView"); return f(d, i, a, v);
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateSemaphore(VkDevice d, const VkSemaphoreCreateInfo* i, const VkAllocationCallbacks* a,
                                                 VkSemaphore* s)
{
    if (Failing("vkCreateSemaphore")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkCreateSemaphore>("vkCreateSemaphore"); return f(d, i, a, s);
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateFence(VkDevice d, const VkFenceCreateInfo* i, const VkAllocationCallbacks* a, VkFence* fe)
{
    if (Failing("vkCreateFence")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkCreateFence>("vkCreateFence"); return f(d, i, a, fe);
}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateCommandPool(VkDevice d, const VkCommandPoolCreateInfo* i, const VkAllocationCallbacks* a,
                                                   VkCommandPool* p)
{
    if (Failing("vkCreateCommandPool")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkCreateCommandPool>("vkCreateCommandPool"); return f(d, i, a, p);
}
VKAPI_ATTR VkResult VKAPI_CALL vkAllocateCommandBuffers(VkDevice d, const VkCommandBufferAllocateInfo* i, VkCommandBuffer* c)
{
    if (Failing("vkAllocateCommandBuffers")) return VK_ERROR_OUT_OF_DEVICE_MEMORY;
    static auto f = Real<PFN_vkAllocateCommandBuffers>("vkAllocateCommandBuffers"); return f(d, i, c);
}
} // extern "C"

namespace
{
// The message's first line, without the "  (File.cpp:42)" that ends it: the reference's line numbers change.
std::string FirstLine(const std::string& message)
{
    std::string line = message.substr(0, message.find('\n'));
    if (const auto at = line.rfind("  ("); at != std::string::npos && line.back() == ')') line.erase(at);
    return line;
}

template <typename T>
void Report(const char* what, const Result<T>& result)
{
    const auto records = g_sink->Records();
    int errors = 0;
    for (const LogRecord& r : records)
        if (r.level == LogLevel::Error) ++errors;
    std::printf("%s\n  %s; %d Error record%s\n", what, result ? "made" : "failed", errors, errors == 1 ? "" : "s");
    for (const LogRecord& r : records)
        if (r.level == LogLevel::Error) std::printf("    %-9s %s\n", r.category.c_str(), FirstLine(r.message).c_str());
    if (!result)
    {
        const Error& e = result.GetError();
        std::printf("  returned: %s (%s), %zu frame%s", std::string(NameOf(e.Code())).c_str(), e.Detail().c_str(),
                    e.Frames().size(), e.Frames().size() == 1 ? "" : "s");
        for (const Error::Frame& f : e.Frames()) std::printf(", \"%s\"", f.what.c_str());
        std::printf("\n");
    }
    g_sink->Clear();
}
} // namespace

int main(int argc, char** argv)
{
    const std::string which = argc > 1 ? argv[1] : "";
    if (which != "buffer" && which != "image" && which != "swapchain") { std::printf("logonce buffer|image|swapchain\n"); return 2; }
    g_sink = std::make_shared<MemorySink>();
    Log::AddSink(g_sink);
    const bool needSurface = which == "swapchain";   // only the swapchain needs a surface, and so the headless extension
    InstanceBuilder instanceBuilder;
    instanceBuilder.SetApplicationName("logonce").SetValidation(false);
    if (needSurface) instanceBuilder.AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension("VK_EXT_headless_surface");
    auto instance = instanceBuilder.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); return 1; }
    VkSurfaceKHR raw = VK_NULL_HANDLE;
    if (needSurface) {
        auto create = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(instance->Handle(), "vkCreateHeadlessSurfaceEXT"));
        VkHeadlessSurfaceCreateInfoEXT si{};
        si.sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT;
        if (!create || create(instance->Handle(), &si, nullptr, &raw) != VK_SUCCESS) { std::printf("no headless surface\n"); return 1; }
    }
    std::optional<decltype(Surface::Adopt(*instance, raw))> surface;
    if (needSurface) surface.emplace(Surface::Adopt(*instance, raw));
    DeviceBuilder deviceBuilder;
    if (needSurface) deviceBuilder.SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    else deviceBuilder.SetPresentRequired(false);
    auto device = deviceBuilder.Build(*instance);
    if ((needSurface && !*surface) || !device) { std::printf("no surface or device\n"); return 1; }
    {
        auto allocator = MemoryAllocator::Create(*device);
        if (!allocator) { std::printf("no allocator\n"); return 1; }
        g_sink->Clear();
        BufferDesc bd;
        bd.size = 256u;
        bd.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        ImageDesc id;
        id.extent = {8u, 8u};
        id.format = VK_FORMAT_R8G8B8A8_UNORM;
        id.usage = VK_IMAGE_USAGE_SAMPLED_BIT;
        const auto swapchain = [&](SwapchainBuilder b) {
            return b.SetExtent(160u, 120u).SetFormat(VK_FORMAT_B8G8R8A8_UNORM).Build(*device, *allocator, **surface);
        };
        if (which == "buffer")
        {
            Report("Buffer::Create, 256 bytes, nothing made to fail", Buffer::Create(*device, *allocator, bd));
            allocator->TrimEmptyBlocks();              // the next allocation needs a block, so calls vkAllocateMemory
            g_fail = "vkAllocateMemory";
            Report("Buffer::Create, vkAllocateMemory fails: MemoryAllocator::Allocate fails", Buffer::Create(*device, *allocator, bd));
            g_fail = "vkBindBufferMemory";
            Report("Buffer::Create, vkBindBufferMemory fails: a failure Create finds itself", Buffer::Create(*device, *allocator, bd));
        }
        else if (which == "image")
        {
            Report("Image::Create, 8 x 8 RGBA8 sampled, nothing made to fail", Image::Create(*device, *allocator, id));
            allocator->TrimEmptyBlocks();
            g_fail = "vkAllocateMemory";
            Report("Image::Create, vkAllocateMemory fails: MemoryAllocator::Allocate fails", Image::Create(*device, *allocator, id));
            g_fail = "vkBindImageMemory";
            Report("Image::Create, vkBindImageMemory fails: a failure Create finds itself", Image::Create(*device, *allocator, id));
        }
        else
        {
            { auto sc = swapchain(SwapchainBuilder()); Report("Swapchain::Create with depth, nothing made to fail", sc); }
            (void)device->WaitIdle();
            allocator->TrimEmptyBlocks();
            const struct { const char* call; const char* what; } kCases[] = {
                {"vkAllocateMemory", "vkAllocateMemory fails: the depth image's allocation"},
                {"vkCreateImageView", "vkCreateImageView fails: Image::Wrap, the first swapchain image"},
                {"vkCreateSemaphore", "vkCreateSemaphore fails: Semaphore::Create, the first render-finished semaphore"},
                {"vkCreateCommandPool", "vkCreateCommandPool fails: CommandPool::Create, frame slot 0"},
                {"vkAllocateCommandBuffers", "vkAllocateCommandBuffers fails: AllocatePrimary, which logs nothing"},
                {"vkCreateFence", "vkCreateFence fails: Fence::Create, frame slot 0"},
            };
            for (const auto& c : kCases)
            {
                g_fail = c.call;
                auto sc = swapchain(SwapchainBuilder());
                Report((std::string("Swapchain::Create, ") + c.what).c_str(), sc);
            }
            g_fail = "";
            auto sc = swapchain(SwapchainBuilder().AddDepthFormat(VK_FORMAT_R8G8B8A8_UNORM));
            Report("Swapchain::Create, depth formats {R8G8B8A8_UNORM} only: FindSupportedFormat's NotSupported, which it does not log", sc);
        }
        (void)device->WaitIdle();
    }
    Log::ClearSinks();
    return 0;
}
