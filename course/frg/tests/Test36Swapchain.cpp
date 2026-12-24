/**
 * @file    Test36Swapchain.cpp
 * @brief   Lesson 36. The choices made before a swapchain is created, and the frame loop on it.
 * @details The choices are decisions over data the surface reported, so they
 *          can be tested by reporting it yourself — including hardware
 *          configurations you do not own. The frame loop runs on a real surface:
 *          a window on Windows, a headless surface (VK_EXT_headless_surface) on Linux.
 */
#include "GpuDevice.hpp"
#include <Resources/Buffer.hpp>
#include <Devices/Extensions.hpp>
#include <Resources/Image.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Sync/Sync.hpp>
#include <algorithm>
#include <memory>
#include <optional>
#include <set>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vulkan/vulkan_win32.h>
#pragma comment(lib, "user32.lib")   // a real window for the swapchain tests; TestEngine.bat links no other system library
#endif
#include "TestSupport.hpp"
#include <Presentation/Swapchain.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Sync;
using namespace FRG::Presentation;

TEST_SUITE("L36")
{

static SurfaceCapabilities Typical()
{
    SurfaceCapabilities caps;
    caps.minImageCount = 2u;
    caps.maxImageCount = 8u;
    caps.currentExtent = VkExtent2D{1280u, 720u};
    caps.minImageExtent = VkExtent2D{1u, 1u};
    caps.maxImageExtent = VkExtent2D{4096u, 4096u};
    return caps;
}

FRG_TEST("The wanted format is chosen when offered",
         "The ordinary path. Everything else here is a way of not getting what "
         "you asked for.",
         "Scan for a match on format, and prefer SRGB_NONLINEAR colour space.")
{
    const std::vector<VkSurfaceFormatKHR> available = {
        {VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
        {VK_FORMAT_B8G8R8A8_SRGB,  VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};
    const auto chosen = ChooseSurfaceFormat(available, VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(chosen.format == VK_FORMAT_B8G8R8A8_SRGB);
}

FRG_TEST("An unavailable format falls back rather than failing",
         "Every surface offers at least one format. Refusing to render because "
         "your first choice is absent would be a poor trade, and the colour "
         "space is recoverable in the shader.",
         "Return the first available entry rather than an error.")
{
    const std::vector<VkSurfaceFormatKHR> available = {
        {VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};
    const auto chosen = ChooseSurfaceFormat(available, VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(chosen.format == VK_FORMAT_R8G8B8A8_UNORM);
}

FRG_TEST("FIFO is the fallback for any present mode",
         "FIFO is the only mode the specification guarantees. Asking for "
         "MAILBOX and getting FIFO is correct behaviour on hardware that lacks "
         "it, not a failure to report.",
         "Scan for the wanted mode; return FIFO when it is absent.")
{
    const std::vector<VkPresentModeKHR> onlyFifo = {VK_PRESENT_MODE_FIFO_KHR};
    CHECK(ChoosePresentMode(onlyFifo, VK_PRESENT_MODE_MAILBOX_KHR)
          == VK_PRESENT_MODE_FIFO_KHR);

    const std::vector<VkPresentModeKHR> both = {
        VK_PRESENT_MODE_FIFO_KHR, VK_PRESENT_MODE_MAILBOX_KHR};
    CHECK(ChoosePresentMode(both, VK_PRESENT_MODE_MAILBOX_KHR)
          == VK_PRESENT_MODE_MAILBOX_KHR);
}

FRG_TEST("Image count is raised to the surface minimum",
         "Asking for fewer images than the surface requires produces a "
         "swapchain that cannot be created, with an error naming a number "
         "rather than a reason.",
         "Clamp upward first.")
{
    auto caps = Typical();
    CHECK(ChooseImageCount(caps, 1u) == 2u);
    CHECK(ChooseImageCount(caps, 3u) == 3u);
}

FRG_TEST("A maximum of zero means no limit, not no images",
         "This is the trap. Vulkan uses maxImageCount == 0 to mean unlimited, "
         "and a naive std::min turns that into a swapchain of zero images that "
         "fails to create.",
         "Special-case zero before clamping downward. Every other value is a "
         "real ceiling.")
{
    auto caps = Typical();
    caps.maxImageCount = 0u;
    CHECK(ChooseImageCount(caps, 6u) == 6u);
    caps.maxImageCount = 3u;
    CHECK(ChooseImageCount(caps, 6u) == 3u);
}

FRG_TEST("A surface that dictates its extent is obeyed",
         "On most platforms currentExtent is the window size and you have no "
         "choice. Using your own value produces a stretched image or a "
         "rejected swapchain.",
         "Any currentExtent other than the sentinel must be returned as-is.")
{
    auto caps = Typical();
    CHECK(ChooseExtent(caps, VkExtent2D{800u, 600u}).width == 1280u);
    CHECK(ChooseExtent(caps, VkExtent2D{800u, 600u}).height == 720u);
}

FRG_TEST("A surface with no opinion lets you choose, within limits",
         "A currentExtent of 0xFFFFFFFF means the platform is deferring to you. "
         "Your value then has to be clamped yourself.",
         "Detect the sentinel, then clamp to minImageExtent and maxImageExtent "
         "on both axes independently.")
{
    auto caps = Typical();
    caps.currentExtent = VkExtent2D{0xFFFFFFFFu, 0xFFFFFFFFu};
    caps.minImageExtent = VkExtent2D{640u, 480u};
    caps.maxImageExtent = VkExtent2D{1920u, 1080u};
    CHECK(ChooseExtent(caps, VkExtent2D{1280u, 720u}).width == 1280u);
    CHECK(ChooseExtent(caps, VkExtent2D{320u, 240u}).width == 640u);
    CHECK(ChooseExtent(caps, VkExtent2D{4000u, 4000u}).height == 1080u);
}

FRG_TEST("An SRGB format is preferred over a UNORM one at equal preference",
         "An _SRGB swapchain format makes the hardware encode on write, which "
         "is Lesson 46 done for free and correctly. Choosing UNORM means doing it "
         "in the shader, or forgetting to.",
         "When the wanted format is absent, prefer an SRGB candidate over a "
         "UNORM one rather than blindly taking element zero.")
{
    const std::vector<VkSurfaceFormatKHR> available = {
        {VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
        {VK_FORMAT_B8G8R8A8_SRGB,  VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};
    const auto chosen = ChooseSurfaceFormat(available, VK_FORMAT_R16G16B16A16_SFLOAT);
    CHECK(chosen.format == VK_FORMAT_B8G8R8A8_SRGB);
}


static SurfaceCapabilities Offered()
{
    SurfaceCapabilities caps = Typical();
    caps.formats = {{VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}, {VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                    {VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},       // the same format twice:
                    {VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_COLOR_SPACE_HDR10_ST2084_EXT}};      // only the colour space tells them apart
    caps.presentModes = {VK_PRESENT_MODE_FIFO_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR};
    caps.supportedUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    caps.supportedTransforms = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR | VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR;
    caps.currentTransform = VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR;
    caps.supportedCompositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR | VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    return caps;
}

FRG_TEST("A colour space of your own is honoured when the surface offers it",
         "HDR10 is a format and a colour space together. Offered, it is used; not offered, the ordinary choice "
         "is made — and the plan says it fell back.",
         "Look for the exact pair first; otherwise ChooseSurfaceFormat as before.")
{
    const auto caps = Offered();
    const auto hdr = ChooseSurfaceFormat(caps.formats, VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_COLOR_SPACE_HDR10_ST2084_EXT);
    CHECK(hdr.colorSpace == VK_COLOR_SPACE_HDR10_ST2084_EXT);
    SwapchainDesc d; d.preferredFormat = VK_FORMAT_R16G16B16A16_SFLOAT; d.preferredColorSpace = VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT;
    const auto plan = PlanSwapchain(caps, d);
    REQUIRE(plan.HasValue());
    CHECK(plan->formatFellBack);
    CHECK(plan->format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
}

FRG_TEST("Present modes are tried in your order; FIFO is always there",
         "MAILBOX if offered, else IMMEDIATE, else FIFO — which every surface must offer. Taking anything but the "
         "first preference is a fallback the log should mention.",
         "The first preference found in what is offered; FIFO otherwise.")
{
    const auto caps = Offered();
    const VkPresentModeKHR mailboxThenImmediate[] = {VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR};
    CHECK(ChoosePresentMode(caps.presentModes, mailboxThenImmediate) == VK_PRESENT_MODE_IMMEDIATE_KHR);
    const VkPresentModeKHR mailboxOnly[] = {VK_PRESENT_MODE_MAILBOX_KHR};
    CHECK(ChoosePresentMode(caps.presentModes, mailboxOnly) == VK_PRESENT_MODE_FIFO_KHR);
    const auto plan = PlanSwapchain(caps, SwapchainBuilder().AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR).AddPresentMode(VK_PRESENT_MODE_IMMEDIATE_KHR).Desc());
    REQUIRE(plan.HasValue());
    CHECK(plan->presentMode == VK_PRESENT_MODE_IMMEDIATE_KHR);
    CHECK(plan->presentModeFellBack);
    CHECK_FALSE(PlanSwapchain(caps, SwapchainDesc{})->presentModeFellBack);
}

FRG_TEST("Composite alpha falls back in a fixed order",
         "Not every compositor offers OPAQUE. When yours is not supported, the first supported of OPAQUE, "
         "PRE_MULTIPLIED, POST_MULTIPLIED, INHERIT is used.",
         "The wanted bit if set; otherwise walk the order.")
{
    CHECK(ChooseCompositeAlpha(VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR | VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) == VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR);
    CHECK(ChooseCompositeAlpha(VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR | VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) == VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR);
}

FRG_TEST("A plan makes every choice, and the log describes it",
         "Format, mode, image count, extent, alpha and the surface's own transform — then one line for the log.",
         "Each Choose function in turn; the transform is the surface's current one unless you asked for another.")
{
    const auto plan = PlanSwapchain(Offered(), SwapchainBuilder().SetFormat(VK_FORMAT_B8G8R8A8_SRGB).SetImageCount(3u).Desc());
    REQUIRE(plan.HasValue());
    CHECK(plan->format.format == VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(plan->imageCount == 3u);
    CHECK(plan->extent.width == 1280u);
    CHECK(plan->transform == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR);
    CHECK(plan->compositeAlpha == VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR);
    CHECK(DescribeSwapchain(*plan) == "1280 x 720, VK_FORMAT_B8G8R8A8_SRGB, VK_PRESENT_MODE_FIFO_KHR, 3 images");
    SwapchainPlan unnamed = *plan;                      // values NameOf has no name for, and a single image
    unnamed.format.format = static_cast<VkFormat>(1234567);
    unnamed.presentMode = static_cast<VkPresentModeKHR>(99);
    unnamed.imageCount = 1u;
    CHECK(DescribeSwapchain(unnamed) == "1280 x 720, VkFormat(1234567), VkPresentModeKHR(99), 1 image");
}

FRG_TEST("A minimised window is its own error, to wait out",
         "A minimised window's surface is 0 x 0, and no swapchain can be that size. That is not a failure to "
         "report and quit on: the render loop waits, then tries again — so it gets a code of its own.",
         "Check the chosen extent before anything else can fail.")
{
    auto caps = Offered(); caps.currentExtent = VkExtent2D{0u, 0u};
    const auto plan = PlanSwapchain(caps, SwapchainDesc{});
    REQUIRE_FALSE(plan.HasValue());
    CHECK(plan.GetError().Code() == ErrorCode::WindowMinimized);
}

FRG_TEST("What the surface cannot do is named",
         "A screenshot needs TRANSFER_SRC; compute writing to the swapchain needs STORAGE. A surface without it "
         "says which usage it lacks — as it does for a transform or array layers it cannot give, or no formats.",
         "Mask the usage asked for against the supported usage and name the bits left over.")
{
    const auto storage = PlanSwapchain(Offered(), SwapchainBuilder().AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Desc());
    REQUIRE_FALSE(storage.HasValue());
    CHECK(storage.GetError().Code() == ErrorCode::NotSupported);
    CHECK(storage.GetError().Detail() == "the surface cannot be used as STORAGE");
    CHECK_FALSE(PlanSwapchain(Offered(), SwapchainBuilder().SetPreTransform(VK_SURFACE_TRANSFORM_ROTATE_180_BIT_KHR).Desc()).HasValue());
    CHECK_FALSE(PlanSwapchain(Offered(), SwapchainBuilder().SetArrayLayers(2u).Desc()).HasValue());
    CHECK_FALSE(PlanSwapchain(Typical(), SwapchainDesc{}).HasValue());
    auto noAlpha = Offered(); noAlpha.supportedCompositeAlpha = 0u;
    const auto alpha = PlanSwapchain(noAlpha, SwapchainDesc{});
    REQUIRE_FALSE(alpha.HasValue());
    CHECK(alpha.GetError().Code() == ErrorCode::NotSupported);
    CHECK(alpha.GetError().Detail() == "the surface supports no composite alpha mode");
    CHECK(PlanSwapchain(Offered(), SwapchainBuilder().AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Desc()).HasValue());
}

FRG_TEST("The create-info is the plan, on your surface, replacing the old swapchain",
         "Every choice lands where Vulkan reads it; the old swapchain is passed so recreation can reuse it; "
         "two queue families share the images concurrently.",
         "Fill VkSwapchainCreateInfoKHR from the description and the plan.")
{
    VkSwapchainPresentModesCreateInfoEXT modes{};  modes.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODES_CREATE_INFO_EXT;
    const auto b = SwapchainBuilder().SetFormat(VK_FORMAT_B8G8R8A8_SRGB).SetImageCount(3u).AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetClipped(false).AddQueueFamily(0u).AddQueueFamily(2u).AddExtensionStruct(&modes);
    const auto plan = PlanSwapchain(Offered(), b.Desc());
    REQUIRE(plan.HasValue());
    const auto surface = reinterpret_cast<VkSurfaceKHR>(uintptr_t{0x5F});
    const auto old = reinterpret_cast<VkSwapchainKHR>(uintptr_t{0x01D});
    const auto i = MakeSwapchainCreateInfo(b.Desc(), *plan, surface, old);
    CHECK(i.surface == surface);
    CHECK(i.minImageCount == 3u);
    CHECK(i.imageFormat == VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(i.imageColorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
    CHECK(i.imageExtent.height == 720u);
    CHECK(i.imageArrayLayers == 1u);
    CHECK(i.imageUsage == (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
    CHECK(i.imageSharingMode == VK_SHARING_MODE_CONCURRENT);
    CHECK(i.queueFamilyIndexCount == 2u);
    CHECK(i.preTransform == VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR);
    CHECK(i.presentMode == VK_PRESENT_MODE_FIFO_KHR);
    CHECK(i.clipped == VK_FALSE);
    CHECK(i.oldSwapchain == old);
    CHECK(i.pNext == &modes);
    const auto one = SwapchainBuilder().AddQueueFamily(0u);    // one family: nothing to share with
    const auto single = MakeSwapchainCreateInfo(one.Desc(), *plan, surface, VK_NULL_HANDLE);
    CHECK(single.imageSharingMode == VK_SHARING_MODE_EXCLUSIVE);
    CHECK(single.oldSwapchain == VK_NULL_HANDLE);
}

FRG_TEST("The swapchain builder replaces defaults when you give your own",
         "Your first present mode, or depth format, replaces the defaults rather than joining them; usage is "
         "added to COLOR_ATTACHMENT. Zero images, frames or layers is a bug.",
         "A flag remembers whether the defaults have been cleared.")
{
    const auto b = SwapchainBuilder().AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR).AddDepthFormat(VK_FORMAT_D16_UNORM).AddDepthFormat(VK_FORMAT_D32_SFLOAT);
    CHECK(b.Desc().presentModes == std::vector<VkPresentModeKHR>{VK_PRESENT_MODE_MAILBOX_KHR});
    CHECK(b.Desc().depthFormats == std::vector<VkFormat>{VK_FORMAT_D16_UNORM, VK_FORMAT_D32_SFLOAT});
    FRG::Test::ExpectAssertions expect;
    const auto bad = SwapchainBuilder().SetImageCount(0u).SetFramesInFlight(0u).SetArrayLayers(0u).AddQueueFamily(1u).AddQueueFamily(1u);
    CHECK(expect.Count() == 4u);
    CHECK(bad.Desc().preferredImageCount == 3u);
}

// ------------------------------------------------------------------ surfaces, swapchains and frames on the GPU

namespace {
#ifdef _WIN32
constexpr const char* kPlatformSurface = VK_KHR_WIN32_SURFACE_EXTENSION_NAME;
#else
constexpr const char* kPlatformSurface = VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME;
#endif
bool PlatformSurfaceOffered()
{
    const auto offered = EnumerateInstanceExtensions();
    return std::find(offered.begin(), offered.end(), std::string(kPlatformSurface)) != offered.end();
}
// An instance with the surface extensions, a surface (a real window's; headless on Linux), a device that can present to
// it, and an allocator - made in that order on the heap, and destroyed in the reverse.
struct SurfaceRig final
{
    std::optional<Instance> instance;
    VkSurfaceKHR raw{VK_NULL_HANDLE};
    std::optional<Surface> surface;
    std::optional<Device> device;
    std::optional<MemoryAllocator> allocator;
#ifdef _WIN32
    HWND window{nullptr};
#endif
    /// @p synchronizationValidation: the validation layer checks every barrier too (Lesson 26), as MakeGpu does.
    explicit SurfaceRig(bool synchronizationValidation = false)
    {
        static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT features{};
        features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
        features.enabledValidationFeatureCount = 1u;
        features.pEnabledValidationFeatures = &kSync;
        // Layer 1.4.357 checks a shader's reads and writes for hazards only with this setting on.
        static const VkBool32 kOn = VK_TRUE;
        static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                       VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
        VkLayerSettingsCreateInfoEXT settings{};
        settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
        settings.settingCount = 1u;
        settings.pSettings = &kShaderAccesses;
        InstanceBuilder ib;
        ib.SetApplicationName("lesson36 test").SetValidation(FRG::Test::ValidationLayerAvailable())
            .AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension(kPlatformSurface);
        if (synchronizationValidation && FRG::Test::ValidationLayerAvailable())
            ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&settings);
        auto i = ib.Build();
        REQUIRE_MESSAGE(i, "no instance with the surface extensions: " << (i ? "" : i.GetError().Detail()));
        instance.emplace(std::move(i).Value());
#ifdef _WIN32
        const HINSTANCE module = GetModuleHandleW(nullptr);
        WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = module; wc.lpszClassName = L"frg_test30";
        RegisterClassW(&wc);
        window = CreateWindowExW(0, L"frg_test30", L"frg lesson 36 test", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 320, 240, nullptr, nullptr, module, nullptr);
        REQUIRE(window);
        ShowWindow(window, SW_SHOWNOACTIVATE);
        VkWin32SurfaceCreateInfoKHR si{}; si.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR; si.hinstance = module; si.hwnd = window;
        REQUIRE(vkCreateWin32SurfaceKHR(instance->Handle(), &si, nullptr, &raw) == VK_SUCCESS);
#else
        const auto create = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(instance->Handle(), "vkCreateHeadlessSurfaceEXT"));
        REQUIRE(create);
        VkHeadlessSurfaceCreateInfoEXT si{}; si.sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT;
        REQUIRE(create(instance->Handle(), &si, nullptr, &raw) == VK_SUCCESS);
#endif
        auto s = Surface::Adopt(*instance, raw);
        REQUIRE_MESSAGE(s, "Adopt failed: " << (s ? "" : s.GetError().Detail()));
        surface.emplace(std::move(s).Value());
        auto d = DeviceBuilder().SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME).Build(*instance);
        REQUIRE_MESSAGE(d, "no device that can present: " << (d ? "" : d.GetError().Detail()));
        device.emplace(std::move(d).Value());
        auto a = MemoryAllocator::Create(*device);
        REQUIRE(a);
        allocator.emplace(std::move(a).Value());
    }
    SurfaceRig(const SurfaceRig&) = delete;
    SurfaceRig& operator=(const SurfaceRig&) = delete;
    ~SurfaceRig()
    {
        if (device) (void)device->WaitIdle();
        allocator.reset(); device.reset(); surface.reset(); instance.reset();
#ifdef _WIN32
        if (window) DestroyWindow(window);
#endif
    }
    Swapchain Make(uint32_t w = 160u, uint32_t h = 120u) const
    {
        auto sc = SwapchainBuilder().SetExtent(w, h).SetFormat(VK_FORMAT_B8G8R8A8_UNORM).AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(*device, const_cast<MemoryAllocator&>(*allocator), *surface);
        REQUIRE_MESSAGE(sc, "no swapchain: " << (sc ? "" : sc.GetError().Detail()));
        return std::move(sc).Value();
    }
};
#define FRG_REQUIRE_SURFACE()                                                                                          \
    do {                                                                                                               \
        FRG_REQUIRE_GPU();                                                                                             \
        if (!PlatformSurfaceOffered()) { MESSAGE(kPlatformSurface << " is not offered here: no surface to test with"); \
                                         FRG::Test::Skipped().insert(FRG::Test::CurrentTitle()); return; }             \
    } while (false)

// One frame: acquire, clear to `colour` (and the depth image, if there is one), optionally copy one pixel out, present.
// BeginFrame leaves the images in their attachment layouts and EndFrame moves the colour image to PRESENT_SRC_KHR, so
// the frame moves it only to copy from it, and back. Returns false on a real failure; an out-of-date swapchain is
// recreated at the same size, as the engine's contract asks of the caller.
bool Frame(Swapchain& sc, VkClearColorValue colour, const Buffer* copyInto, std::vector<FrameContext>* seen = nullptr)
{
    auto f = sc.BeginFrame();
    if (!f && f.GetError().Code() == ErrorCode::NotSupported) return bool(sc.Recreate(sc.Extent()));
    if (!f) return false;
    if (seen) seen->push_back(*f);
    const VkCommandBuffer c = f->commandBuffer;
    VkRenderingAttachmentInfo ca{};
    ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = f->colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = colour;
    VkRenderingAttachmentInfo da{};
    da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = f->depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo ri{};
    ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, f->extent}; ri.layerCount = 1u; ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
    if (f->depthView != VK_NULL_HANDLE && sc.DepthFormat() == VK_FORMAT_D32_SFLOAT) ri.pDepthAttachment = &da;
    vkCmdBeginRendering(c, &ri);
    vkCmdEndRendering(c);
    if (copyInto) {
        TransitionImage(c, f->colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy cp{}; cp.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u}; cp.imageOffset = {5, 5, 0}; cp.imageExtent = {1u, 1u, 1u};
        vkCmdCopyImageToBuffer(c, f->colorImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, copyInto->Handle(), 1u, &cp);
        TransitionImage(c, f->colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    }
    auto e = sc.EndFrame(*f);
    if (!e && e.GetError().Code() == ErrorCode::NotSupported) return bool(sc.Recreate(sc.Extent()));
    return bool(e);
}
} // namespace

FRG_TEST("A surface is adopted and destroyed with its instance; binary semaphores are made",
         "The surface is the window as Vulkan sees it. The engine adopts one the platform made, and must destroy it before "
         "its instance - or the layer reports it as the instance goes.",
         "An error as the instance goes means the surface was never destroyed: Adopt's deleter calls vkDestroySurfaceKHR with "
         "the instance. A semaphore that says it is a timeline means Create chained a type it was not asked for.")
{
    FRG_REQUIRE_SURFACE();
    const FRG::Test::ValidationWatch watch;
    {
        SurfaceRig rig;
        CHECK(rig.surface->Handle() == rig.raw);
        const auto none = Surface::Adopt(*rig.instance, VK_NULL_HANDLE);
        REQUIRE_FALSE(none.HasValue());
        CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
        auto binary = Semaphore::Create(*rig.device);
        REQUIRE(binary);
        CHECK(binary->Handle() != VK_NULL_HANDLE);
        CHECK_MESSAGE(!binary->IsTimeline(), "a plain semaphore says it is a timeline");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A swapchain is made to fit the surface",
         "A swapchain larger than the window, with fewer images than the surface allows, or in a format it cannot show, "
         "is refused - or on some drivers accepted and shown wrong.",
         "An image count below the surface's minimum means ChooseImageCount's answer was not used; an extent other than "
         "asked, on a surface that lets you choose, means ChooseExtent was not. No depth format means the depth image was "
         "never made.")
{
    FRG_REQUIRE_SURFACE();
    const FRG::Test::ValidationWatch watch;
    {
        SurfaceRig rig;
        const Swapchain sc = rig.Make();
        VkSurfaceCapabilitiesKHR caps{};
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(rig.device->PhysicalHandle(), rig.raw, &caps);
        CHECK_MESSAGE(sc.ImageCount() >= caps.minImageCount, sc.ImageCount() << " images; the surface's minimum is " << caps.minImageCount);
        if (caps.maxImageCount) CHECK(sc.ImageCount() <= caps.maxImageCount);
        if (caps.currentExtent.width == 0xFFFFFFFFu) CHECK_MESSAGE((sc.Extent().width == 160u && sc.Extent().height == 120u), "the extent asked for was 160 x 120; got " << sc.Extent().width << " x " << sc.Extent().height);
        else CHECK_MESSAGE((sc.Extent().width == caps.currentExtent.width && sc.Extent().height == caps.currentExtent.height), "the window is " << caps.currentExtent.width << " x " << caps.currentExtent.height << "; the swapchain " << sc.Extent().width << " x " << sc.Extent().height);
        CHECK(sc.ColorFormat() != VK_FORMAT_UNDEFINED);
        CHECK_MESSAGE(sc.DepthFormat() != VK_FORMAT_UNDEFINED, "the swapchain has no depth image");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Frames are acquired, drawn and presented - and the image holds what was drawn",
         "The frame loop is what every interactive program runs: acquire an image, draw, present. Each step waits on the "
         "one before through a semaphore; get one wrong and the validation layer reports it, or the screen shows the "
         "previous frame.",
         "A validation error at vkQueueSubmit2 or vkQueuePresentKHR means a semaphore is missing or reused: the acquire "
         "signals one the submit waits on, and the submit signals one the present waits on. The wrong colour means the "
         "frame's command buffer was not the one submitted.")
{
    FRG_REQUIRE_SURFACE();
    const FRG::Test::ValidationWatch watch;
    {
        SurfaceRig rig;
        Swapchain sc = rig.Make();
        auto readback = BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostVisible).Build(*rig.device, *rig.allocator);
        REQUIRE(readback);
        for (int i = 0; i < 6; ++i) REQUIRE_MESSAGE(Frame(sc, {{0.f, 1.f, 0.f, 1.f}}, i == 2 ? &*readback : nullptr), "frame " << i << " failed");
        REQUIRE(rig.device->WaitIdle());
        const auto* px = static_cast<const uint8_t*>(readback->MappedData());   // B8G8R8A8: green is the second byte
        CHECK_MESSAGE((px[0] == 0 && px[1] == 255 && px[2] == 0), "the presented image does not hold the green that was drawn");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Each frame in flight uses its own command buffer, in turn",
         "Frames in flight overlap: while the GPU draws one, the CPU records the next. Two frames sharing a command buffer "
         "or a semaphore overwrite each other mid-flight.",
         "The same command buffer for every frame, or frame indices that do not cycle, mean the frame slots are not rotated. "
         "A validation error saying a semaphore or command buffer is still in use means BeginFrame did not wait on the "
         "slot's fence before reusing it.")
{
    FRG_REQUIRE_SURFACE();
    const FRG::Test::ValidationWatch watch;
    {
        SurfaceRig rig;
        Swapchain sc = rig.Make();
        std::vector<FrameContext> seen;
        for (int i = 0; i < 12; ++i) REQUIRE_MESSAGE(Frame(sc, {{0.f, 0.f, 1.f, 1.f}}, nullptr, &seen), "frame " << i << " failed");
        REQUIRE(rig.device->WaitIdle());
        std::set<uint32_t> indices;
        std::set<VkCommandBuffer> buffers;
        for (const FrameContext& f : seen) { indices.insert(f.frameIndex); buffers.insert(f.commandBuffer); }
        CHECK_MESSAGE(indices.size() >= 2u, "every frame had frame index " << *indices.begin() << " - the slots do not rotate");
        CHECK_MESSAGE(buffers.size() >= 2u, "every frame recorded into the same command buffer");
        for (size_t k = 1; k < seen.size(); ++k)
            CHECK_MESSAGE(seen[k].frameIndex != seen[k - 1].frameIndex, "frames " << k - 1 << " and " << k << " used the same slot back to back");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The frame's barriers wait for the presentation engine and for the frame before",
         "A swapchain image comes back from the presentation engine, which may still be reading it when the acquire "
         "returns; and one depth image serves every frame in flight. The barriers BeginFrame and EndFrame record must order "
         "the frame after both, or synchronization validation reports a hazard (Lesson 36, Steps 5 and 6; the layer of "
         "SDK 1.4.357 reports nothing for a present barrier whose destination stage is NONE, Step 7).",
         "A WRITE_AFTER_READ hazard at vkQueueSubmit2 (SYNC-HAZARD-WRITE-AFTER-READ): the colour barrier's source half "
         "is not COLOR_ATTACHMENT_OUTPUT, the stage the acquire semaphore is waited at. A hazard on the depth image: its source half does not name the "
         "fragment tests and their write. VUID-VkPresentInfoKHR-pImageIndices-01430 at vkQueuePresentKHR: EndFrame did "
         "not move the image to PRESENT_SRC_KHR. No depthImage: FrameContext lost it.")
{
    FRG_REQUIRE_SURFACE();
    const FRG::Test::ValidationWatch watch;
    {
        SurfaceRig rig(true);
        Swapchain sc = rig.Make();
        std::vector<FrameContext> seen;
        for (int i = 0; i < 6; ++i) REQUIRE_MESSAGE(Frame(sc, {{1.f, 0.f, 0.f, 1.f}}, nullptr, &seen), "frame " << i << " failed");
        REQUIRE(rig.device->WaitIdle());
        CHECK_MESSAGE(seen.front().depthImage != VK_NULL_HANDLE, "the frame has a depth view but no depth image");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Recreate gives a swapchain of the new size, and frames go on",
         "Windows are resized, and a swapchain cannot be: it is replaced. Everything made for the old size - images, views, "
         "the depth image - must be made again, and the old ones destroyed once the GPU is done with them.",
         "A validation error means something "
         "of the old swapchain was destroyed while still in use (wait for the device first), or never destroyed at all.")
{
    FRG_REQUIRE_SURFACE();
    const FRG::Test::ValidationWatch watch;
    {
        SurfaceRig rig;
        Swapchain sc = rig.Make();
        for (int i = 0; i < 3; ++i) REQUIRE(Frame(sc, {{1.f, 0.f, 0.f, 1.f}}, nullptr));
        REQUIRE_MESSAGE(sc.Recreate({96u, 72u}), "Recreate failed");
        for (int i = 0; i < 3; ++i) REQUIRE_MESSAGE(Frame(sc, {{1.f, 0.f, 0.f, 1.f}}, nullptr), "frame " << i << " after Recreate failed");
        REQUIRE(rig.device->WaitIdle());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ found by the object-layer guard: every public function tested

FRG_TEST("The remaining swapchain and semaphore setters land in the description",
         "Premultiplied alpha, no depth image, a name for the debugger: small choices, invisible until they matter.",
         "A default where the value was set means the setter did not store it.")
{
    SwapchainBuilder b;
    b.SetDepth(false).SetCompositeAlpha(VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR).AddFlags(VK_SWAPCHAIN_CREATE_MUTABLE_FORMAT_BIT_KHR).SetDebugName("main");
    CHECK_FALSE(b.Desc().enableDepth);
    CHECK(b.Desc().compositeAlpha == VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR);
    CHECK(b.Desc().flags == VK_SWAPCHAIN_CREATE_MUTABLE_FORMAT_BIT_KHR);
    CHECK(b.Desc().debugName == "main");
    CHECK(SemaphoreBuilder().SetDebugName("present").Desc().debugName == "present");
}

FRG_TEST("SemaphoreBuilder builds a binary semaphore",
         "The frame loop's semaphores are made this way.",
         "A failure, or a timeline, means Build did not pass its description to Semaphore::Create.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto s = SemaphoreBuilder().SetDebugName("image available").Build(gpu.device);
        REQUIRE_MESSAGE(s, "Build failed: " << (s ? "" : s.GetError().Detail()));
        CHECK(s->Handle() != VK_NULL_HANDLE);
        CHECK_FALSE(s->IsTimeline());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The swapchain hands out its handle and its images, for code that acquires and presents itself",
         "The framework (Lesson 37) does its own acquiring and presenting, with a frame shape of its own: it needs the "
         "VkSwapchainKHR and the images, wrapped, in the order vkAcquireNextImageKHR numbers them.",
         "Handle returns swapchain_'s handle; Images returns images_ as a span.")
{
    FRG_REQUIRE_SURFACE();
    const FRG::Test::ValidationWatch watch;
    {
        SurfaceRig rig;
        const Swapchain sc = rig.Make();
        REQUIRE(sc.Handle() != VK_NULL_HANDLE);
        uint32_t count = 0u;
        vkGetSwapchainImagesKHR(rig.device->Handle(), sc.Handle(), &count, nullptr);
        std::vector<VkImage> raw(count);
        vkGetSwapchainImagesKHR(rig.device->Handle(), sc.Handle(), &count, raw.data());
        const auto images = sc.Images();
        REQUIRE(images.size() == count);
        CHECK(images.size() == sc.ImageCount());
        for (uint32_t i = 0; i < count; ++i)
        {
            CHECK_MESSAGE(images[i].Handle() == raw[i], "image " << i << " is not the swapchain's image " << i);
            CHECK(images[i].View() != VK_NULL_HANDLE);
            CHECK(images[i].Format() == sc.ColorFormat());
            CHECK(images[i].IsBorrowed());
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
