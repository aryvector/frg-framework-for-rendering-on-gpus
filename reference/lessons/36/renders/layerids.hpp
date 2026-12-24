// Lesson 36's measuring programs (measure36.cpp, recreate36.cpp): every error the validation layer reports, as the
// layer names it (pMessageIdName), with the call it came from and its whole text, read from a messenger of the
// program's own (the layer's text does not start with the ID). The messenger returns VK_FALSE: the call goes on, as
// under the course's surface tests, which install no messenger that stops calls. Also the window both programs present to.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifdef _WIN32
#include <windows.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_win32.h>
#pragma comment(lib, "user32.lib")
#else
#include <vulkan/vulkan.h>
#endif
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace m36
{
struct Message { std::string id, call, text; };
inline std::vector<Message>& Messages() { static std::vector<Message> m; return m; }

// The text on one line: line breaks and tabs as spaces, runs of spaces as one, no space at either end.
inline std::string OneLine(const char* s)
{
    std::string out;
    for (const char* p = s; p && *p; ++p) {
        const char ch = (*p == '\n' || *p == '\t' || *p == '\r') ? ' ' : *p;
        if (ch == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += ch;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

// The words of `text` from `from`, in lines of at most `width` characters, each after `indent`.
inline std::string Folded(const std::string& text, const std::string& indent, std::size_t width = 100)
{
    std::string out, line;
    for (std::size_t from = 0; from < text.size();) {
        std::size_t to = text.find(' ', from);
        if (to == std::string::npos) to = text.size();
        const std::string word = text.substr(from, to - from);
        if (!line.empty() && line.size() + 1 + word.size() > width) { out += indent + line + "\n"; line.clear(); }
        line += (line.empty() ? "" : " ") + word;
        from = to + 1;
    }
    if (!line.empty()) out += indent + line + "\n";
    return out;
}

// A messenger of the program's own, for the errors of the validation layer, for as long as it lives. With the
// environment variable FRG_M36_MESSAGES naming a file, every message is also appended to it whole (make.py sets it).
class IdMessenger final
{
public:
    explicit IdMessenger(VkInstance instance) : instance_{instance}
    {
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        destroy_ = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (!create || !destroy_) return;
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                const VkDebugUtilsMessengerCallbackDataEXT* d, void*) -> VkBool32 {
            Message m;
            m.id = d && d->pMessageIdName ? d->pMessageIdName : "(no ID)";
            m.text = OneLine(d ? d->pMessage : nullptr);
            // The text starts with the call ("vkQueueSubmit2(): ..."); anything else, no call.
            const auto paren = m.text.find("()");
            if (m.text.rfind("vk", 0) == 0 && paren != std::string::npos && paren < 64) m.call = m.text.substr(0, paren + 2);
            if (const char* path = std::getenv("FRG_M36_MESSAGES"))
                if (FILE* f = std::fopen(path, "a")) { std::fprintf(f, "[%s] %s\n", m.id.c_str(), m.text.c_str()); std::fclose(f); }
            Messages().push_back(std::move(m));
            return VK_FALSE;   // the call goes on
        };
        if (create(instance, &mi, nullptr, &messenger_) != VK_SUCCESS) messenger_ = VK_NULL_HANDLE;
    }
    ~IdMessenger() { if (messenger_ != VK_NULL_HANDLE) destroy_(instance_, messenger_, nullptr); }
    IdMessenger(const IdMessenger&) = delete;
    IdMessenger& operator=(const IdMessenger&) = delete;
    [[nodiscard]] bool Ok() const noexcept { return messenger_ != VK_NULL_HANDLE; }

private:
    VkInstance                          instance_{VK_NULL_HANDLE};
    PFN_vkDestroyDebugUtilsMessengerEXT destroy_{nullptr};
    VkDebugUtilsMessengerEXT            messenger_{VK_NULL_HANDLE};
};

// A window and its surface, made as the course's surface tests make theirs (Test36Swapchain.cpp, SurfaceRig): a
// 320 x 240 window, shown without taking the focus, and a VK_KHR_win32_surface of it.
// On Linux, as there: a VK_EXT_headless_surface, with no window behind it.
#ifdef _WIN32
#define M36_JOIN(a, b) a##b
using SurfaceInfo = M36_JOIN(VkWin32, SurfaceCreateInfoKHR);   // the create-info of vkCreateWin32SurfaceKHR
#define FRG_M36_SURFACE VK_KHR_WIN32_SURFACE_EXTENSION_NAME
#else
#define FRG_M36_SURFACE VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME
struct Window
{
    VkSurfaceKHR surface{VK_NULL_HANDLE};
    explicit Window(VkInstance instance, const wchar_t*)
    {
        const auto create = reinterpret_cast<PFN_vkCreateHeadlessSurfaceEXT>(vkGetInstanceProcAddr(instance, "vkCreateHeadlessSurfaceEXT"));
        const VkHeadlessSurfaceCreateInfoEXT si{VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT, nullptr, 0u};
        if (!create || create(instance, &si, nullptr, &surface) != VK_SUCCESS) surface = VK_NULL_HANDLE;
    }
};
#endif
#ifdef _WIN32
struct Window
{
    HWND hwnd{nullptr};
    VkSurfaceKHR surface{VK_NULL_HANDLE};
    explicit Window(VkInstance instance, const wchar_t* title)
    {
        const HINSTANCE module = GetModuleHandleW(nullptr);
        WNDCLASSW wc{}; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = module; wc.lpszClassName = L"frg_measure36";
        RegisterClassW(&wc);
        hwnd = CreateWindowExW(0, L"frg_measure36", title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 320, 240, nullptr, nullptr, module, nullptr);
        if (!hwnd) return;
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        SurfaceInfo si{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
        si.hinstance = module; si.hwnd = hwnd;
        if (vkCreateWin32SurfaceKHR(instance, &si, nullptr, &surface) != VK_SUCCESS) surface = VK_NULL_HANDLE;
    }
    ~Window() { if (hwnd) DestroyWindow(hwnd); }   // the surface is the program's Surface's to destroy, before this
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    // The window's inside, without its frame and title bar: what a surface of it reports as its size.
    [[nodiscard]] std::string ClientSize() const
    {
        RECT r{}; GetClientRect(hwnd, &r);
        return std::to_string(r.right - r.left) + " x " + std::to_string(r.bottom - r.top);
    }
};
#endif

// The layer setting the course's surface tests turn on (Test36Swapchain.cpp, SurfaceRig): layer 1.4.357 checks a
// shader's reads and writes for hazards only with it. Chained into the instance's create-info.
struct ShaderAccessSetting
{
    VkBool32 on{VK_TRUE};
    VkLayerSettingEXT setting{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on};
    VkLayerSettingsCreateInfoEXT info{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u, &setting};
};
} // namespace m36
