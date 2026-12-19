// Lesson 36's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 36 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer files (answer/src), which are linked first, so the answer's definitions are what runs.
// The GPU traces run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357. As the
// tests' SurfaceRig does: an instance with the surface extensions and FRG's own messenger, a 320 x 240 window opened
// with SW_SHOWNOACTIVATE, its surface made with vkCreateWin32SurfaceKHR and adopted, a device that can present to it,
// an allocator. One more messenger keeps the id of each error the layer reports and answers VK_FALSE, as FRG's does:
// a reported call goes on.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <Presentation/Swapchain.hpp>
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_win32.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#pragma comment(lib, "user32.lib")

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;
using namespace FRG::Presentation;

// ---- the layer's reports: the message id of each error, kept; VK_FALSE, so the call goes on (as FRG's messenger)
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(data->pMessageIdName ? data->pMessageIdName : "");
    if (*::trace::Variant()) std::printf("  report: %s\n", g_reports.back().c_str());
    return VK_FALSE;
}
static bool Reported(const std::string& id)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(id) != std::string::npos; });
}
static VkDebugUtilsMessengerCreateInfoEXT KeepInfo()
{
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    return mi;
}

// ---- a log sink, and an assertion counter, for what the traces claim of them
struct Captured
{
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    Captured() { Log::AddSink(sink); Log::SetLevel(LogLevel::Debug); }
    ~Captured() { Log::ClearSinks(); Log::Reset(); }
    bool Has(LogLevel level, const std::string& text) const
    {
        for (const LogRecord& r : sink->Records())
            if (r.level == level && r.message == text) return true;
        return false;
    }
    size_t Count(LogLevel level) const
    {
        size_t n = 0;
        for (const LogRecord& r : sink->Records()) n += r.level == level;
        return n;
    }
};

// ---- the platform's part (Step 2): a 320 x 240 window, as the tests open one, and its surface
#define M36_JOIN(a, b) a##b
using SurfaceInfo = M36_JOIN(VkWin32, SurfaceCreateInfoKHR);   // the create-info of vkCreateWin32SurfaceKHR
static HWND g_window = nullptr;
static VkSurfaceKHR WindowSurface(const Instance& instance)
{
    const HINSTANCE module = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = module;
    wc.lpszClassName = L"frg_traces36";
    RegisterClassW(&wc);
    g_window = CreateWindowExW(0, L"frg_traces36", L"lesson 36 traces", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                               320, 240, nullptr, nullptr, module, nullptr);
    ShowWindow(g_window, SW_SHOWNOACTIVATE);
    SurfaceInfo si{};
    si.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    si.hinstance = module;
    si.hwnd = g_window;
    VkSurfaceKHR raw = VK_NULL_HANDLE;
    vkCreateWin32SurfaceKHR(instance.Handle(), &si, nullptr, &raw);
    return raw;
}
static void CloseWindow36()
{
    if (g_window) DestroyWindow(g_window);
    g_window = nullptr;
}

// ---- an instance as the tests' SurfaceRig makes it, with the keeping messenger in front (it sees vkDestroyInstance)
struct Rig
{
    std::optional<Instance> instance;
    VkDebugUtilsMessengerEXT keep{VK_NULL_HANDLE};
    VkSurfaceKHR raw{VK_NULL_HANDLE};
    std::optional<Surface> surface;
    std::optional<Device> device;
    std::optional<MemoryAllocator> allocator;
    HWND window{nullptr};
    ~Rig()
    {
        if (device) (void)device->WaitIdle();
        allocator.reset();
        device.reset();
        surface.reset();
        if (keep)
        {
            const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
                vkGetInstanceProcAddr(instance->Handle(), "vkDestroyDebugUtilsMessengerEXT"));
            if (destroy) destroy(instance->Handle(), keep, nullptr);
        }
        instance.reset();
        CloseWindow36();
    }
};
static VkDebugUtilsMessengerCreateInfoEXT g_front;
static std::unique_ptr<Rig> MakeInstance(bool sync)
{
    static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    static VkValidationFeaturesEXT features{};
    features.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
    features.enabledValidationFeatureCount = 1u;
    features.pEnabledValidationFeatures = &kSync;
    static const VkBool32 kOn = VK_TRUE;
    static const VkLayerSettingEXT kShaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                   VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &kOn};
    static VkLayerSettingsCreateInfoEXT settings{};
    settings.sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    settings.settingCount = 1u;
    settings.pSettings = &kShaderAccesses;
    g_front = KeepInfo();
    InstanceBuilder ib;
    ib.SetApplicationName("lesson 36 traces").SetValidation(true)
        .AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)
        .AddExtensionStruct(&g_front);
    if (sync) ib.AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&settings);
    auto instance = ib.Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Rig> rig(new Rig);
    rig->instance.emplace(std::move(instance).Value());
    const VkDebugUtilsMessengerCreateInfoEXT mi = KeepInfo();
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(rig->instance->Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(rig->instance->Handle(), &mi, nullptr, &rig->keep);
    g_reports.clear();
    return rig;
}
static std::unique_ptr<Rig> MakeRig(bool sync)
{
    std::unique_ptr<Rig> rig = MakeInstance(sync);
    rig->raw = WindowSurface(*rig->instance);
    rig->window = g_window;
    rig->surface.emplace(Surface::Adopt(*rig->instance, rig->raw).Value());
    auto device = DeviceBuilder().SetSurface(rig->raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME).Build(*rig->instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    rig->device.emplace(std::move(device).Value());
    rig->allocator.emplace(MemoryAllocator::Create(*rig->device).Value());
    return rig;
}
#define RIG(sync)                                                     \
    auto rig = MakeRig(sync);                                         \
    [[maybe_unused]] const Device& device = *rig->device;             \
    [[maybe_unused]] MemoryAllocator& allocator = *rig->allocator;    \
    [[maybe_unused]] const Surface& surface = *rig->surface;          \
    [[maybe_unused]] HWND window = rig->window

// The page's ClearFrame: rendering that clears the frame's colour image to `colour` and its depth image to 1, and
// draws nothing; recorded into the frame's command buffer, between BeginFrame's barriers and EndFrame's.
static void ClearFrame(const FrameContext& f, VkClearColorValue colour)
{
    VkRenderingAttachmentInfo ca{};
    ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    ca.imageView = f.colorView;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    ca.clearValue.color = colour;
    VkRenderingAttachmentInfo da{};
    da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    da.imageView = f.depthView;
    da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    da.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo ri{};
    ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    ri.renderArea = {{0, 0}, f.extent};
    ri.layerCount = 1u;
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachments = &ca;
    if (f.depthView != VK_NULL_HANDLE) ri.pDepthAttachment = &da;
    vkCmdBeginRendering(f.commandBuffer, &ri);
    vkCmdEndRendering(f.commandBuffer);
}
static const VkClearColorValue kGreen{{0.f, 1.f, 0.f, 1.f}};
static bool Is(VkExtent2D e, uint32_t w, uint32_t h) { return e.width == w && e.height == h; }
// In the build of a wrong version, a GPU trace runs only if it checks that version: a frame loop broken some other
// way may wait for ever on an image never handed back.
static bool Skip(std::initializer_list<const char*> about)
{
    const char* v = ::trace::Variant();
    if (!*v) return false;
    for (const char* a : about)
        if (std::strcmp(a, v) == 0) return false;
    return true;
}

// Step 2's window as FRG's structure (measured: renders/make.out), for the CPU traces of Steps 10 and 12
static SurfaceCapabilities WindowCaps()
{
    SurfaceCapabilities caps;
    caps.minImageCount = 1u;
    caps.maxImageCount = 0u;
    caps.currentExtent = {304u, 201u};
    caps.minImageExtent = {1u, 1u};
    caps.maxImageExtent = {16384u, 16384u};
    caps.formats = {{VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                    {VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};
    caps.presentModes = {VK_PRESENT_MODE_FIFO_KHR};
    caps.supportedUsage = 0x8009Fu;
    caps.supportedCompositeAlpha = 0x7u;
    return caps;
}

// =====================================================================================================================
// Step 10: the choices, on Step 2's window
TRACE(step10_choices)
{
    std::vector<VkSurfaceFormatKHR> offered = {{VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                                               {VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};   // Step 2's
    VkSurfaceFormatKHR a = ChooseSurfaceFormat(offered, VK_FORMAT_B8G8R8A8_UNORM);        // B8G8R8A8_UNORM, listed second
    CHECK(a.format == VK_FORMAT_B8G8R8A8_UNORM && a.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
    WRONG("one_pass", a.format == VK_FORMAT_B8G8R8A8_SRGB);
    VkSurfaceFormatKHR b = ChooseSurfaceFormat(offered, VK_FORMAT_R16G16B16A16_SFLOAT);   // B8G8R8A8_SRGB: an _SRGB one
    CHECK(b.format == VK_FORMAT_B8G8R8A8_SRGB && b.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
    VkSurfaceFormatKHR c = ChooseSurfaceFormat({}, VK_FORMAT_B8G8R8A8_UNORM);             // UNDEFINED: nothing offered
    CHECK(c.format == VK_FORMAT_UNDEFINED && c.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
    VkPresentModeKHR m = ChoosePresentMode({VK_PRESENT_MODE_FIFO_KHR}, VK_PRESENT_MODE_MAILBOX_KHR);   // FIFO
    CHECK(m == VK_PRESENT_MODE_FIFO_KHR);
    SurfaceCapabilities caps;            // Step 2's window, in FRG's structure
    caps.minImageCount = 1u;
    caps.maxImageCount = 0u;             // no maximum
    caps.currentExtent = {304u, 201u};
    caps.minImageExtent = {1u, 1u};
    caps.maxImageExtent = {16384u, 16384u};
    uint32_t n = ChooseImageCount(caps, 3u);           // 3
    CHECK(n == 3u);
    WRONG("min_zero", n == 0u);
    VkExtent2D e = ChooseExtent(caps, {160u, 120u});   // 304 x 201: the window has decided
    CHECK(Is(e, 304u, 201u));
    WRONG("clamp_always", Is(e, 160u, 120u));
    VkCompositeAlphaFlagBitsKHR alpha = ChooseCompositeAlpha(0x7u, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR);   // OPAQUE
    CHECK(alpha == VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR);
}

// Step 10's further cases (the tests' own) and By-hand answers
TRACE(byhand_step10_cases)
{
    const std::vector<VkSurfaceFormatKHR> tests = {{VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                                                   {VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                                                   {VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                                                   {VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_COLOR_SPACE_HDR10_ST2084_EXT}};
    CHECK(ChooseSurfaceFormat(tests, VK_FORMAT_B8G8R8A8_SRGB).format == VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(ChooseSurfaceFormat({{VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}}, VK_FORMAT_B8G8R8A8_SRGB).format ==
          VK_FORMAT_R8G8B8A8_UNORM);
    const std::vector<VkSurfaceFormatKHR> unormFirst = {{VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                                                        {VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};
    CHECK(ChooseSurfaceFormat(unormFirst, VK_FORMAT_R16G16B16A16_SFLOAT).format == VK_FORMAT_B8G8R8A8_SRGB);
    CHECK(ChooseSurfaceFormat(tests, VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_COLOR_SPACE_HDR10_ST2084_EXT).colorSpace ==
          VK_COLOR_SPACE_HDR10_ST2084_EXT);
    CHECK(ChooseSurfaceFormat(tests, VK_FORMAT_A2B10G10R10_UNORM_PACK32).colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
    CHECK(ChoosePresentMode({VK_PRESENT_MODE_FIFO_KHR, VK_PRESENT_MODE_MAILBOX_KHR}, VK_PRESENT_MODE_MAILBOX_KHR) ==
          VK_PRESENT_MODE_MAILBOX_KHR);
    const VkPresentModeKHR prefs[] = {VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR};
    const VkPresentModeKHR prefsBoth[] = {VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_FIFO_KHR};
    CHECK(ChoosePresentMode({VK_PRESENT_MODE_FIFO_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR}, prefs) == VK_PRESENT_MODE_IMMEDIATE_KHR);
    const VkPresentModeKHR mailboxOnly[] = {VK_PRESENT_MODE_MAILBOX_KHR};
    CHECK(ChoosePresentMode({VK_PRESENT_MODE_FIFO_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR}, mailboxOnly) == VK_PRESENT_MODE_FIFO_KHR);
    // your order wins: FIFO listed first by the surface, IMMEDIATE first in yours
    CHECK(ChoosePresentMode({VK_PRESENT_MODE_FIFO_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR}, prefsBoth) == VK_PRESENT_MODE_IMMEDIATE_KHR);
    WRONG("surface_order", ChoosePresentMode({VK_PRESENT_MODE_FIFO_KHR, VK_PRESENT_MODE_IMMEDIATE_KHR}, prefsBoth) ==
                               VK_PRESENT_MODE_FIFO_KHR);
    SurfaceCapabilities t;
    t.minImageCount = 2u; t.maxImageCount = 0u;
    CHECK(ChooseImageCount(t, 6u) == 6u);
    CHECK(ChooseImageCount(t, 1u) == 2u);
    t.maxImageCount = 3u;
    CHECK(ChooseImageCount(t, 6u) == 3u);
    WRONG("min_zero", ChooseImageCount(t, 6u) == 3u);
    SurfaceCapabilities free;
    free.currentExtent = {0xFFFFFFFFu, 0xFFFFFFFFu};
    free.minImageExtent = {640u, 480u};
    free.maxImageExtent = {1920u, 1080u};
    CHECK(Is(ChooseExtent(free, {320u, 240u}), 640u, 480u));
    CHECK(Is(ChooseExtent(free, {4000u, 4000u}), 1920u, 1080u));
    CHECK(Is(ChooseExtent(free, {1280u, 720u}), 1280u, 720u));
    CHECK(ChooseCompositeAlpha(VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR | VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
                               VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) == VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR);
    CHECK(ChooseCompositeAlpha(VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR | VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
                               VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) == VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR);
    WRONG("alpha_skip_wanted", ChooseCompositeAlpha(VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR | VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
                                                    VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) == VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR);
    CHECK(ChooseCompositeAlpha(0u, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) == VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR);
}

// =====================================================================================================================
// Step 11: the builder
TRACE(step11_builder)
{
    int assertions = 0;                                                                   //~
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });              //~
    SwapchainBuilder b;
    b.AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR).AddPresentMode(VK_PRESENT_MODE_FIFO_KHR);   // presentModes: MAILBOX, FIFO
    CHECK(b.Desc().presentModes == std::vector<VkPresentModeKHR>({VK_PRESENT_MODE_MAILBOX_KHR, VK_PRESENT_MODE_FIFO_KHR}));
    WRONG("add_joins", b.Desc().presentModes.size() == 3u && b.Desc().presentModes.front() == VK_PRESENT_MODE_FIFO_KHR);
    b.AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT);       // imageUsage: COLOR_ATTACHMENT | TRANSFER_SRC
    CHECK(b.Desc().imageUsage == (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
    b.SetImageCount(0u);                               // an assertion; preferredImageCount still 3
    CHECK(assertions == 1 && b.Desc().preferredImageCount == 3u);
    WRONG("zero_stored", assertions == 1 && b.Desc().preferredImageCount == 0u);
    b.AddQueueFamily(0u).AddQueueFamily(0u);           // an assertion; queueFamilies: 0
    CHECK(assertions == 2 && b.Desc().queueFamilies == std::vector<uint32_t>({0u}));
    SetAssertHandler(nullptr);                                                            //~
}

// Step 11's By-hand answers and further cases
TRACE(byhand_step11_cases)
{
    int assertions = 0;
    SetAssertHandler([&assertions](const AssertionInfo&) { ++assertions; });
    SwapchainBuilder d;
    d.AddDepthFormat(VK_FORMAT_D16_UNORM).AddDepthFormat(VK_FORMAT_D32_SFLOAT);
    CHECK(d.Desc().depthFormats == std::vector<VkFormat>({VK_FORMAT_D16_UNORM, VK_FORMAT_D32_SFLOAT}));
    d.SetFramesInFlight(0u).SetArrayLayers(0u);
    CHECK(assertions == 2 && d.Desc().framesInFlight == 2u && d.Desc().arrayLayers == 1u);
    SetAssertHandler(nullptr);
    CHECK(SwapchainBuilder().Desc().presentModes == std::vector<VkPresentModeKHR>({VK_PRESENT_MODE_FIFO_KHR}));
    CHECK(SwapchainBuilder().Desc().depthFormats.size() == 3u);
}

// =====================================================================================================================
// Step 12: the plan, on Step 2's window
TRACE(step12_plan)
{
    SurfaceCapabilities caps = WindowCaps();                                              //~
    Result<SwapchainPlan> plan = PlanSwapchain(caps, SwapchainDesc{});   // the defaults: B8G8R8A8_UNORM, FIFO, 3 images
        // 304 x 201, B8G8R8A8_UNORM in SRGB_NONLINEAR, FIFO, 3 images, IDENTITY, OPAQUE; nothing fell back
    CHECK(plan && Is(plan->extent, 304u, 201u) && plan->format.format == VK_FORMAT_B8G8R8A8_UNORM &&
          plan->format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR && plan->presentMode == VK_PRESENT_MODE_FIFO_KHR &&
          plan->imageCount == 3u && plan->transform == VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR &&
          plan->compositeAlpha == VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR && !plan->formatFellBack && !plan->presentModeFellBack);
    std::string line = DescribeSwapchain(*plan);   // "304 x 201, VK_FORMAT_B8G8R8A8_UNORM, VK_PRESENT_MODE_FIFO_KHR, 3 images"
    CHECK(line == "304 x 201, VK_FORMAT_B8G8R8A8_UNORM, VK_PRESENT_MODE_FIFO_KHR, 3 images");
    SwapchainDesc asked = SwapchainBuilder().SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT)
                              .AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR).Desc();
    Result<SwapchainPlan> fell = PlanSwapchain(caps, asked);
        // B8G8R8A8_SRGB, FIFO: formatFellBack and presentModeFellBack both true
    CHECK(fell && fell->format.format == VK_FORMAT_B8G8R8A8_SRGB && fell->presentMode == VK_PRESENT_MODE_FIFO_KHR &&
          fell->formatFellBack && fell->presentModeFellBack);
    WRONG("fell_never", fell && !fell->formatFellBack);
    caps.currentExtent = {0u, 0u};                 // the window minimised (Step 8)
    Result<SwapchainPlan> none = PlanSwapchain(caps, SwapchainDesc{});
        // WindowMinimized: "the window is minimised (0 x 0): wait until it has a size"
    CHECK(!none && none.GetError().Code() == ErrorCode::WindowMinimized &&
          none.GetError().Detail() == "the window is minimised (0 x 0): wait until it has a size");
    WRONG("minimised_final", !none && none.GetError().Code() == ErrorCode::NotSupported);
}

// Step 12's By-hand answers and further cases
TRACE(byhand_step12_cases)
{
    SurfaceCapabilities caps = WindowCaps();
    SwapchainDesc depth;
    depth.imageUsage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    auto d = PlanSwapchain(caps, depth);
    CHECK(!d && d.GetError().Code() == ErrorCode::NotSupported && d.GetError().Detail() == "the surface cannot be used as 0x20");
    SwapchainDesc layers;
    layers.arrayLayers = 2u;
    auto l = PlanSwapchain(caps, layers);
    CHECK(!l && l.GetError().Detail() == "2 array layers asked for; the surface allows 1");
    SwapchainDesc turned;
    turned.preTransform = VK_SURFACE_TRANSFORM_ROTATE_90_BIT_KHR;
    auto t = PlanSwapchain(caps, turned);
    CHECK(!t && t.GetError().Detail() == "the surface does not support the transform 0x2");
    SurfaceCapabilities tc;                      // the tests' surface: TRANSFER_SRC only
    tc.formats = {{VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}};
    tc.presentModes = {VK_PRESENT_MODE_FIFO_KHR};
    tc.currentExtent = {1280u, 720u};
    tc.supportedUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    SwapchainDesc storage;
    storage.imageUsage |= VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    auto s = PlanSwapchain(tc, storage);
    CHECK(!s && s.GetError().Detail() == "the surface cannot be used as STORAGE");
    SurfaceCapabilities empty = WindowCaps();
    empty.formats.clear();
    auto e = PlanSwapchain(empty, SwapchainDesc{});
    CHECK(!e && e.GetError().Detail() == "the surface offers no formats");
    SwapchainPlan odd;
    odd.extent = {1280u, 720u};
    odd.format.format = static_cast<VkFormat>(1234567);
    odd.presentMode = static_cast<VkPresentModeKHR>(99);
    odd.imageCount = 1u;
    CHECK(DescribeSwapchain(odd) == "1280 x 720, VkFormat(1234567), VkPresentModeKHR(99), 1 image");
}

// =====================================================================================================================
// Step 13: the create-info, from Step 12's plan
TRACE(step13_createinfo)
{
    const SwapchainPlan plan = PlanSwapchain(WindowCaps(), SwapchainDesc{}).Value();     //~
    VkSurfaceKHR surface = reinterpret_cast<VkSurfaceKHR>(uintptr_t{0x5});   // made-up handles: nothing reaches the GPU
    VkSwapchainKHR old = reinterpret_cast<VkSwapchainKHR>(uintptr_t{0x9});
    SwapchainDesc desc = SwapchainBuilder().AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT).SetClipped(false)
                             .AddQueueFamily(0u).AddQueueFamily(2u).Desc();
    VkSwapchainCreateInfoKHR info = MakeSwapchainCreateInfo(desc, plan, surface, old);
        // surface 0x5, minImageCount 3, B8G8R8A8_UNORM in SRGB_NONLINEAR, 304 x 201, 1 array layer,
        // usage COLOR_ATTACHMENT | TRANSFER_SRC, CONCURRENT with families 0 and 2, IDENTITY, OPAQUE, FIFO,
        // clipped VK_FALSE, oldSwapchain 0x9, pNext null
    CHECK(info.sType == VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR && info.surface == surface && info.minImageCount == 3u &&
          info.imageFormat == VK_FORMAT_B8G8R8A8_UNORM && info.imageColorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR &&
          Is(info.imageExtent, 304u, 201u) && info.imageArrayLayers == 1u &&
          info.imageUsage == (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT) &&
          info.imageSharingMode == VK_SHARING_MODE_CONCURRENT && info.queueFamilyIndexCount == 2u &&
          info.pQueueFamilyIndices == desc.queueFamilies.data() && info.preTransform == VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR &&
          info.compositeAlpha == VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR && info.presentMode == VK_PRESENT_MODE_FIFO_KHR &&
          info.clipped == VK_FALSE && info.oldSwapchain == old && info.pNext == nullptr);
}

// Step 13's further cases: one family, and your structure in pNext
TRACE(byhand_step13_cases)
{
    const SwapchainPlan plan = PlanSwapchain(WindowCaps(), SwapchainDesc{}).Value();
    VkSwapchainPresentModesCreateInfoEXT modes{};
    modes.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODES_CREATE_INFO_EXT;
    SwapchainDesc one = SwapchainBuilder().AddQueueFamily(0u).AddExtensionStruct(&modes).Desc();
    VkSwapchainCreateInfoKHR info = MakeSwapchainCreateInfo(one, plan, VK_NULL_HANDLE, VK_NULL_HANDLE);
    CHECK(info.imageSharingMode == VK_SHARING_MODE_EXCLUSIVE && info.queueFamilyIndexCount == 0u && info.pNext == &modes &&
          info.oldSwapchain == VK_NULL_HANDLE && info.clipped == VK_TRUE);
    WRONG("concurrent_one", info.imageSharingMode == VK_SHARING_MODE_CONCURRENT && info.queueFamilyIndexCount == 1u);
}

// =====================================================================================================================
// Step 14: a surface adopted, a device that presents to it, semaphores
TRACE(step14_surface)
{
    if (Skip({})) return;                                                             //~
    auto rig = MakeInstance(false);                                                       //~
    const Instance& instance = *rig->instance;                                            //~
    VkSurfaceKHR raw = WindowSurface(instance);                // a 320 x 240 window's surface (Step 2)
    Result<Surface> surface = Surface::Adopt(instance, raw);   // owns raw: Handle() is raw
    CHECK(surface && surface->Handle() == raw);
    Result<Surface> none = Surface::Adopt(instance, VK_NULL_HANDLE);
        // InvalidArgument: "Surface::Adopt was given a null surface"
    CHECK(!none && none.GetError().Code() == ErrorCode::InvalidArgument &&
          none.GetError().Detail() == "Surface::Adopt was given a null surface");
    Device device = DeviceBuilder().SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME)
                        .Build(instance).Value();              // a GPU, and a queue family, that can present to raw
    Result<Semaphore> ready = Semaphore::Create(device);       // binary: IsTimeline() false
    CHECK(ready && ready->Handle() != VK_NULL_HANDLE && !ready->IsTimeline());
    Result<Semaphore> named = SemaphoreBuilder().SetDebugName("image available").Build(device);   // binary too
    CHECK(named && named->Handle() != VK_NULL_HANDLE && !named->IsTimeline() && g_reports.empty());
}

// Step 14's By-hand: the surface's deleter, seen as the instance goes (the keeping messenger is in front of it)
TRACE(byhand_step14_order)
{
    if (Skip({"surface_kept"})) return;
    {
        auto rig = MakeInstance(false);
        VkSurfaceKHR raw = WindowSurface(*rig->instance);
        {
            Result<Surface> surface = Surface::Adopt(*rig->instance, raw);
            CHECK(surface);
        }
        rig.reset();   // the instance goes after the surface
    }
    CHECK(g_reports.empty());
    WRONG("surface_kept", Reported("VUID-vkDestroyInstance-instance-00629"));
    {
        RIG(false);
        {
            Result<Semaphore> s = Semaphore::Create(device);
            CHECK(s);
        }
        CHECK(g_reports.empty());
    }
}

// =====================================================================================================================
// Step 15: the swapchain, made on the window
TRACE(step15_create)
{
    if (Skip({"wrap_format"})) return;                                                //~
    RIG(false);                                                                           //~
    Captured log;                                                                         //~
    Swapchain sc = SwapchainBuilder().SetExtent(160u, 120u).AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                       .Build(device, allocator, surface).Value();
        // log: Swapchain created: 304 x 201, VK_FORMAT_B8G8R8A8_UNORM, VK_PRESENT_MODE_FIFO_KHR, 3 images
        // Extent() 304 x 201, not 160 x 120: the window has decided. ImageCount() 3. DepthFormat() D32_SFLOAT
    CHECK(log.Has(LogLevel::Info, "Swapchain created: 304 x 201, VK_FORMAT_B8G8R8A8_UNORM, VK_PRESENT_MODE_FIFO_KHR, 3 images"));
    CHECK(Is(sc.Extent(), 304u, 201u) && sc.ImageCount() == 3u && sc.ColorFormat() == VK_FORMAT_B8G8R8A8_UNORM &&
          sc.DepthFormat() == VK_FORMAT_D32_SFLOAT && g_reports.empty());
}

// Step 15's further cases: fallbacks logged as warnings; 2 images and no depth (the first swapchain gone first)
TRACE(byhand_step15_fallbacks)
{
    if (Skip({"wrap_format"})) return;
    RIG(false);
    Captured log;
    Swapchain other = SwapchainBuilder().SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT).AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR)
                          .SetImageCount(2u).SetDepth(false).Build(device, allocator, surface).Value();
    CHECK(log.Has(LogLevel::Warning, "Present mode VK_PRESENT_MODE_MAILBOX_KHR is not offered: using VK_PRESENT_MODE_FIFO_KHR"));
    CHECK(log.Has(LogLevel::Warning, "Format VK_FORMAT_R16G16B16A16_SFLOAT is not offered: using VK_FORMAT_B8G8R8A8_SRGB"));
    CHECK(log.Has(LogLevel::Info, "Swapchain created: 304 x 201, VK_FORMAT_B8G8R8A8_SRGB, VK_PRESENT_MODE_FIFO_KHR, 2 images"));
    CHECK(other.ImageCount() == 2u && other.DepthFormat() == VK_FORMAT_UNDEFINED && log.Count(LogLevel::Warning) == 2u);
    CHECK(g_reports.empty());
    WRONG("wrap_format", Reported("VUID-VkImageViewCreateInfo-image-12397"));
}

// =====================================================================================================================
// Step 16: BeginFrame
TRACE(step16_begin)
{
    if (Skip({})) return;                                                             //~
    RIG(false);                                                                           //~
    Swapchain sc = SwapchainBuilder().Build(device, allocator, surface).Value();         //~
    Result<FrameContext> f = sc.BeginFrame();
        // imageIndex 0, frameIndex 0, extent 304 x 201, a colour view and a depth view;
        // the slot's command buffer recording, the two barriers in it
    CHECK(f && f->imageIndex == 0u && f->frameIndex == 0u && Is(f->extent, 304u, 201u) && f->colorView != VK_NULL_HANDLE &&
          f->depthView != VK_NULL_HANDLE && f->commandBuffer != VK_NULL_HANDLE);
    ClearFrame(*f, kGreen);                                                               //~
    Result<void> ended = sc.EndFrame(*f);                                                 //~
    CHECK(ended);
    CHECK(g_reports.empty());
}

// =====================================================================================================================
// Step 17: EndFrame, and frames in turn
TRACE(step17_frames)
{
    if (Skip({"slot_stays"})) return;                                                 //~
    RIG(false);                                                                           //~
    Swapchain sc = SwapchainBuilder().Build(device, allocator, surface).Value();         //~
    std::vector<std::pair<uint32_t, uint32_t>> seen;   // (frameIndex, imageIndex) of each frame
    for (int i = 0; i < 6; ++i)
    {
        FrameContext f = sc.BeginFrame().Value();
        seen.push_back({f.frameIndex, f.imageIndex});
        ClearFrame(f, kGreen);
        Result<void> shown = sc.EndFrame(f);   // success, each time
        CHECK(shown);
    }
    // seen: (0, 0), (1, 0), (0, 0), (1, 0), (0, 0), (1, 0): the slots in turn; image 0 every time
    for (const auto& s : seen) std::printf("  step17 seen (%u, %u)\n", s.first, s.second);   //~
    CHECK((seen == std::vector<std::pair<uint32_t, uint32_t>>{{0u, 0u}, {1u, 0u}, {0u, 0u}, {1u, 0u}, {0u, 0u}, {1u, 0u}}));
    WRONG("slot_stays", seen.size() == 6u && seen[1].first == 0u);
    CHECK(g_reports.empty());
}

// Step 17's By-hand answers: the frame's barriers under synchronization validation
TRACE(byhand_step17_sync)
{
    if (Skip({"colour_src_none", "depth_src_none", "wait_bottom", "present_no_wait", "no_present_layout", "no_fence_wait"})) return;
    RIG(true);
    Swapchain sc = SwapchainBuilder().Build(device, allocator, surface).Value();
    int failed = 0;
    for (int i = 0; i < 6; ++i)
    {
        auto f = sc.BeginFrame();
        if (!f) { ++failed; break; }
        ClearFrame(*f, kGreen);
        auto e = sc.EndFrame(*f);
        if (!e) { ++failed; break; }
    }
    CHECK(failed == 0 && g_reports.empty());
    WRONG("colour_src_none", failed == 1 && Reported("SYNC-HAZARD-WRITE-AFTER-READ"));
    WRONG("depth_src_none", failed == 1 && Reported("SYNC-HAZARD-WRITE-AFTER-WRITE"));
    WRONG("wait_bottom", failed == 1 && Reported("SYNC-HAZARD-WRITE-AFTER-READ"));
    WRONG("present_no_wait", Reported("VUID-vkQueueSubmit2-semaphore-03868"));
    WRONG("no_present_layout", Reported("VUID-VkPresentInfoKHR-pImageIndices-01430"));
    WRONG("no_fence_wait", Reported("VUID-vkAcquireNextImageKHR-semaphore-01779") || Reported("VUID-vkResetFences-pFences-01123"));
}

// =====================================================================================================================
// Step 18: Recreate, with the window as it is, resized, and minimised
TRACE(step18_recreate)
{
    if (Skip({"recreate_no_wait"})) return;                                           //~
    RIG(false);                                                                           //~
    Captured log;                                                                         //~
    Swapchain sc = SwapchainBuilder().Build(device, allocator, surface).Value();         //~
    for (int i = 0; i < 3; ++i)                                                           //~
    {                                                                                     //~
        FrameContext f = sc.BeginFrame().Value();                                         //~
        ClearFrame(f, kGreen);                                                            //~
        Result<void> ended = sc.EndFrame(f);                                              //~
        CHECK(ended);
    }                                                                                     //~
    Result<void> same = sc.Recreate({96u, 72u});    // success; Extent() 304 x 201 still: the window decides
    CHECK(same && Is(sc.Extent(), 304u, 201u));
    CHECK(log.Has(LogLevel::Info, "Swapchain recreated: 304 x 201, VK_FORMAT_B8G8R8A8_UNORM, VK_PRESENT_MODE_FIFO_KHR, 3 images"));
    WRONG("recreate_no_wait", Reported("VUID-vkDestroyImage-image-01000"));
    SetWindowPos(window, nullptr, 0, 0, 400, 300, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);   // the window resized
    FrameContext f = sc.BeginFrame().Value();       // success: this driver does not say "out of date"
    ClearFrame(f, kGreen);
    Result<void> shown = sc.EndFrame(f);            // success too; the swapchain is still 304 x 201
    CHECK(shown && Is(sc.Extent(), 304u, 201u));
    Result<void> bigger = sc.Recreate({96u, 72u});  // success; Extent() 384 x 261: the window's new inside
    CHECK(bigger && Is(sc.Extent(), 384u, 261u));
    ShowWindow(window, SW_MINIMIZE);
    Result<void> gone = sc.Recreate({96u, 72u});
        // WindowMinimized: "the window is minimised (0 x 0): wait until it has a size"
    CHECK(!gone && gone.GetError().Code() == ErrorCode::WindowMinimized &&
          gone.GetError().Detail() == "the window is minimised (0 x 0): wait until it has a size");
    CHECK(g_reports.empty());
}

// =====================================================================================================================
// Step 19: the handle and the images
TRACE(step19_handle)
{
    if (Skip({})) return;                                                             //~
    RIG(false);                                                                           //~
    Swapchain sc = SwapchainBuilder().Build(device, allocator, surface).Value();         //~
    VkSwapchainKHR handle = sc.Handle();              // the swapchain sc owns now
    std::span<const Image> images = sc.Images();      // 3, in vkGetSwapchainImagesKHR's order, each borrowed
    uint32_t count = 0u;                                                                  //~
    vkGetSwapchainImagesKHR(device.Handle(), handle, &count, nullptr);                    //~
    std::vector<VkImage> raw(count);                                                      //~
    vkGetSwapchainImagesKHR(device.Handle(), handle, &count, raw.data());                 //~
    CHECK(handle != VK_NULL_HANDLE && images.size() == 3u && count == 3u);
    bool same = images.size() == raw.size();                                              //~
    for (size_t i = 0; same && i < raw.size(); ++i)                                       //~
        same = images[i].Handle() == raw[i] && images[i].IsBorrowed() && images[i].View() != VK_NULL_HANDLE;   //~
    CHECK(same);
    CHECK(g_reports.empty());
}
