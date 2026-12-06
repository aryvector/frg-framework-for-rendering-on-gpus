// fixit 36a - "No need to move the image back: EndFrame moves it to PRESENT_SRC_KHR next anyway."
// Run it, read what it reports, and fix Screenshot.hpp; leave main.cpp as it is.
// main.cpp runs 6 frames on your Lesson 36 engine, with the validation layer on: each clears the swapchain's image to
// orange, and frame 2 also takes a screenshot of pixel (5, 5) with the colleague's RecordScreenshot. It passes when
// every frame ends, the screenshot holds the orange, and the layer reports nothing.
#include "Screenshot.hpp"
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstdio>
#include <optional>
#include <string>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vulkan/vulkan_win32.h>
#pragma comment(lib, "user32.lib")
#endif

namespace {
// Clears the frame's colour image, in the layout BeginFrame leaves it in.
void Clear(const FRG::Presentation::FrameContext& frame, VkClearColorValue colour)
{
    VkRenderingAttachmentInfo ca{};
    ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = frame.colorView;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = colour;
    VkRenderingInfo ri{};
    ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, frame.extent}; ri.layerCount = 1u;
    ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
    vkCmdBeginRendering(frame.commandBuffer, &ri);
    vkCmdEndRendering(frame.commandBuffer);
}
} // namespace

int main()
{
#ifdef _WIN32
    const char* platform = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
#else
    const char* platform = "VK_EXT_headless_surface";
#endif
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit 36a").AddRequiredLayer("VK_LAYER_KHRONOS_validation")
                        .SetValidation(true).AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension(platform)
                        .Build();
    if (!instance) {
        std::printf("no instance with the validation layer and %s: %s\n", platform, instance.GetError().Detail().c_str());
        return 2;
    }
    VkSurfaceKHR raw = VK_NULL_HANDLE;
#ifdef _WIN32
    const HINSTANCE module = GetModuleHandleW(nullptr);
    WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = module; wc.lpszClassName = L"frg_fixit36a";
    RegisterClassW(&wc);
    HWND window = CreateWindowExW(0, L"frg_fixit36a", L"fixit 36a", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                  320, 240, nullptr, nullptr, module, nullptr);
    if (!window) { std::printf("no window\n"); return 2; }
    ShowWindow(window, SW_SHOWNOACTIVATE);
    VkWin32SurfaceCreateInfoKHR si{}; si.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR; si.hinstance = module; si.hwnd = window;
    if (vkCreateWin32SurfaceKHR(instance->Handle(), &si, nullptr, &raw) != VK_SUCCESS) { std::printf("no surface\n"); return 2; }
#else
    auto create = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(instance->Handle(), "vkCreateHeadlessSurfaceEXT"));
    VkHeadlessSurfaceCreateInfoEXT si{}; si.sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT;
    if (!create || create(instance->Handle(), &si, nullptr, &raw) != VK_SUCCESS) { std::printf("no surface\n"); return 2; }
#endif
    int result = 1;
    {
        auto surface = FRG::Presentation::Surface::Adopt(*instance, raw);
        if (!surface) { std::printf("Adopt failed\n"); return 2; }
        auto device = FRG::Devices::DeviceBuilder().SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME).Build(*instance);
        if (!device) { std::printf("no device that can present\n"); return 2; }
        auto allocator = FRG::GpuMemory::AllocatorBuilder().Build(*device);
        if (!allocator) { std::printf("no allocator\n"); return 2; }
        auto shot = FRG::Resources::BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                        .SetMemory(FRG::GpuMemory::MemoryUsage::HostCached).SetDebugName("screenshot").Build(*device, *allocator);
        if (!shot) { std::printf("no buffer\n"); return 2; }
        std::optional<FRG::Presentation::Swapchain> swapchain;
        {
            auto sc = FRG::Presentation::SwapchainBuilder().SetExtent(160u, 120u).SetFormat(VK_FORMAT_B8G8R8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, *allocator, *surface);
            if (!sc) { std::printf("no swapchain: %s\n", sc.GetError().Detail().c_str()); return 2; }
            swapchain.emplace(std::move(sc).Value());
        }

        const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
        const VkClearColorValue orange{{1.0f, 0.5f, 0.0f, 1.0f}};
        int ended = 0;
        for (int k = 0; k < 6; ++k) {
            auto frame = swapchain->BeginFrame();
            if (!frame) { std::printf("frame %d: BeginFrame failed: %s\n", k, frame.GetError().Detail().c_str()); break; }
            Clear(*frame, orange);
            if (k == 2) RecordScreenshot(*frame, *shot, 5, 5);
            auto end = swapchain->EndFrame(*frame);
            const std::string why = end ? std::string() : end.GetError().Detail();
            std::printf("frame %d: slot %u, image %u, %s%.110s\n", k, frame->frameIndex, frame->imageIndex,
                        end ? "ended" : "EndFrame failed: ", why.c_str());
            ended += end ? 1 : 0;
        }
        (void)device->WaitIdle();
        const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
        if (!shot->Invalidate()) { std::printf("invalidate failed\n"); return 1; }
        const auto* px = static_cast<const uint8_t*>(shot->MappedData());     // B8G8R8A8: blue, green, red, alpha
        const bool orangeSeen = px[2] == 255 && (px[1] == 127 || px[1] == 128) && px[0] == 0;
        std::printf("\nframes ended: %d of 6\n", ended);
        std::printf("the screenshot's pixel: red %u, green %u, blue %u: %s\n", px[2], px[1], px[0], orangeSeen ? "orange" : "NOT the orange");
        std::printf("validation errors: %llu\n", static_cast<unsigned long long>(errors));
        const bool ok = ended == 6 && orangeSeen && errors == 0u;
        std::printf(ok ? "PASS\n" : "FAIL\n");
        result = ok ? 0 : 1;
    }
#ifdef _WIN32
    DestroyWindow(window);
#endif
    return result;
}
