// Lesson 73's measurements, in plain Vulkan with the validation layer: what the course's GPU says about sparse images,
// a sparse image's tiles and mip tail, which tiles a shader finds resident after a few are bound, what an unbound tile
// reads as, two tiles bound to one page, and what the layer says of each likely mistake in a bind.
// On the course's GPU only 1 to 3 run: it has none of the sparse features, so no sparse image can be made.
#include <vulkan/vulkan.h>
#include "childprobe.hpp"
#include <shaderc/shaderc.h>


#include <algorithm>
#include <array>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
{
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        const std::string text = data->pMessage ? data->pMessage : "";
        // A hazard names the buffer it is on, by the name it was given: "for VkBuffer 0x...[totals]".
        std::string on;
        const size_t buffer = text.find("for VkBuffer ");
        const size_t open = buffer == std::string::npos ? buffer : text.find('[', buffer);
        const size_t close = open == std::string::npos ? open : text.find(']', open);
        if (close != std::string::npos && close > open + 1u) on = text.substr(open + 1u, close - open - 1u);
        const std::string key = on.empty() ? id : id + ", on " + on;
        bool before = false;
        for (const auto& seen : g_ids) before = before || seen == key;
        g_ids.push_back(key);
        if (!before)                                             // each kind once, as it first comes; Said counts them
        {
            std::printf("    the layer: %s\n", key.c_str());
            std::fflush(stdout);
        }
        const size_t at = text.find("The Vulkan spec states: ");
        bool seen = false;
        for (const auto& w : g_words) seen = seen || w.first == id;
        if (!seen && at == std::string::npos)                    // no specification words: the layer's own message, once
        {
            g_words.emplace_back(id, text);
            std::fprintf(stderr, "%s\n    %s\n", id.c_str(), text.c_str());
            std::fflush(stderr);
        }
        if (!seen && at != std::string::npos)
        {
            std::string words = text.substr(at + 24u);
            const size_t link = words.find(" (https://");
            if (link != std::string::npos) words.resize(link);
            g_words.emplace_back(id, words);
            std::fprintf(stderr, "%s\n    %s\n", id.c_str(), words.c_str());   // at once: a case that hangs is killed
            std::fflush(stderr);
        }
    }
    return VK_FALSE;
}

// The words, wrapped at 88 columns after an indent.
void PrintWrapped(const std::string& text, const char* indent)
{
    std::string line;
    size_t pos = 0u;
    while (pos < text.size())
    {
        size_t space = text.find(' ', pos);
        if (space == std::string::npos) space = text.size();
        const std::string word = text.substr(pos, space - pos);
        if (!line.empty() && std::strlen(indent) + line.size() + 1u + word.size() > 88u)
        {
            std::printf("%s%s\n", indent, line.c_str());
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        pos = space + 1u;
    }
    if (!line.empty()) std::printf("%s%s\n", indent, line.c_str());
}

// The layer's errors are printed as they come (OnMessage); this says so when there were none since the mark.
void Said(size_t mark)
{
    if (g_ids.size() == mark) std::printf("    the layer: nothing\n");
    else if (g_ids.size() - mark > 1u) std::printf("    the layer's errors in all: %zu\n", g_ids.size() - mark);
}

const char* Name(VkResult r)
{
    switch (r)
    {
        case VK_SUCCESS: return "VK_SUCCESS";
        case VK_TIMEOUT: return "VK_TIMEOUT";
        case VK_NOT_READY: return "VK_NOT_READY";
        case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
        case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_UNKNOWN: return "VK_ERROR_UNKNOWN";
        case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
        default: return "another VkResult";
    }
}

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(bool aliasing = true, bool makeDevice = true)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = 1u;
        ici.ppEnabledExtensionNames = &ext;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        if (!makeDevice) return;   // the device's answers need no VkDevice
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueFamilyIndex = 0u;
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.features.sparseBinding = VK_TRUE;
        f2.features.sparseResidencyImage2D = VK_TRUE;
        f2.features.sparseResidencyAliased = aliasing ? VK_TRUE : VK_FALSE;
        f2.features.shaderResourceResidency = VK_TRUE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &f2;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        if (const VkResult r = vkCreateDevice(physical, &di, nullptr, &device); r != VK_SUCCESS)
        {
            std::printf("    vkCreateDevice with sparseBinding, sparseResidencyImage2D, sparseResidencyAliased and\n"
                        "    shaderResourceResidency on: %s\n", Name(r));
            std::exit(1);
        }
        vkGetDeviceQueue(device, 0u, 0u, &queue);
    }
    ~Gpu()
    {
        if (device)
        {
            vkDeviceWaitIdle(device);
            vkDestroyDevice(device, nullptr);
        }
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
            instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;
};

using childprobe::Case;


uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}

std::vector<uint32_t> CompileWith(const char* glsl, const std::vector<const char*>& defines)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    for (const char* d : defines) shaderc_compile_options_add_macro_definition(o, d, std::strlen(d), "1", 1u);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), shaderc_compute_shader, "d.comp", "main", o);
    if (shaderc_result_get_compilation_status(r) != shaderc_compilation_status_success)
    {
        std::printf("compile failed: %s\n", shaderc_result_get_error_message(r));
        std::exit(1);
    }
    const auto* w = reinterpret_cast<const uint32_t*>(shaderc_result_get_bytes(r));
    std::vector<uint32_t> words(w, w + shaderc_result_get_length(r) / 4u);
    shaderc_result_release(r);
    shaderc_compile_options_release(o);
    shaderc_compiler_release(c);
    return words;
}



constexpr uint32_t kW = 1000u, kH = 600u, kMips = 10u;      // not a multiple of a tile on either side

const char* FormatName(VkFormat f)
{
    switch (f)
    {
        case VK_FORMAT_R8_UNORM: return "R8_UNORM";
        case VK_FORMAT_R8G8_UNORM: return "R8G8_UNORM";
        case VK_FORMAT_R8G8B8A8_UNORM: return "R8G8B8A8_UNORM";
        case VK_FORMAT_R16G16B16A16_SFLOAT: return "R16G16B16A16_SFLOAT";
        case VK_FORMAT_R32G32B32A32_SFLOAT: return "R32G32B32A32_SFLOAT";
        case VK_FORMAT_D32_SFLOAT: return "D32_SFLOAT";
        default: return "another format";
    }
}

std::string Flags(VkSparseImageFormatFlags f)
{
    std::string s;
    if (f & VK_SPARSE_IMAGE_FORMAT_SINGLE_MIPTAIL_BIT) s += " SINGLE_MIPTAIL";
    if (f & VK_SPARSE_IMAGE_FORMAT_ALIGNED_MIP_SIZE_BIT) s += " ALIGNED_MIP_SIZE";
    if (f & VK_SPARSE_IMAGE_FORMAT_NONSTANDARD_BLOCK_SIZE_BIT) s += " NONSTANDARD_BLOCK_SIZE";
    return s.empty() ? " none" : s;
}

VkImage MakeSparse(const Gpu& gpu, bool aliased, VkFormat format = VK_FORMAT_R8G8B8A8_UNORM)
{
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT | (aliased ? VK_IMAGE_CREATE_SPARSE_ALIASED_BIT : 0u);
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = format;
    ci.extent = {kW, kH, 1u};
    ci.mipLevels = kMips;
    ci.arrayLayers = 1u;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VkImage image{};
    const VkResult r = vkCreateImage(gpu.device, &ci, nullptr, &image);
    if (r != VK_SUCCESS) { std::printf("    vkCreateImage: %s\n", Name(r)); std::exit(1); }
    return image;
}

struct Layout
{
    VkMemoryRequirements memory{};
    VkSparseImageMemoryRequirements sparse{};
    uint32_t count{0u};
};

Layout LayoutOf(const Gpu& gpu, VkImage image)
{
    Layout l;
    vkGetImageMemoryRequirements(gpu.device, image, &l.memory);
    vkGetImageSparseMemoryRequirements(gpu.device, image, &l.count, nullptr);
    if (l.count > 0u)
    {
        std::vector<VkSparseImageMemoryRequirements> all(l.count);
        vkGetImageSparseMemoryRequirements(gpu.device, image, &l.count, all.data());
        l.sparse = all[0];
    }
    return l;
}

VkDeviceMemory Allocate(const Gpu& gpu, const Layout& l, VkDeviceSize bytes)
{
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = bytes;
    ai.memoryTypeIndex = TypeFor(gpu, l.memory.memoryTypeBits, 0u);
    VkDeviceMemory memory{};
    vkAllocateMemory(gpu.device, &ai, nullptr, &memory);
    return memory;
}

// One tile of the image at mip 0, its offset and extent in texels, the extent cut at the image's edge.
VkSparseImageMemoryBind Tile(uint32_t x, uint32_t y, uint32_t mip, VkDeviceMemory memory, VkDeviceSize offset,
                             uint32_t w = 128u, uint32_t h = 128u)
{
    VkSparseImageMemoryBind b{};
    b.subresource = {VK_IMAGE_ASPECT_COLOR_BIT, mip, 0u};
    b.offset = {int32_t(x * 128u), int32_t(y * 128u), 0};
    b.extent = {w, h, 1u};
    b.memory = memory;
    b.memoryOffset = offset;
    return b;
}

// vkQueueBindSparse of image binds and opaque (mip tail) binds, waited for.
VkResult Bind(const Gpu& gpu, VkImage image, const std::vector<VkSparseImageMemoryBind>& tiles,
              const std::vector<VkSparseMemoryBind>& opaque)
{
    VkSparseImageMemoryBindInfo ib{image, uint32_t(tiles.size()), tiles.data()};
    VkSparseImageOpaqueMemoryBindInfo ob{image, uint32_t(opaque.size()), opaque.data()};
    VkBindSparseInfo bi{VK_STRUCTURE_TYPE_BIND_SPARSE_INFO};
    bi.imageBindCount = tiles.empty() ? 0u : 1u;
    bi.pImageBinds = &ib;
    bi.imageOpaqueBindCount = opaque.empty() ? 0u : 1u;
    bi.pImageOpaqueBinds = &ob;
    VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence{};
    vkCreateFence(gpu.device, &fi, nullptr, &fence);
    const VkResult r = vkQueueBindSparse(gpu.queue, 1u, &bi, fence);
    if (r == VK_SUCCESS) vkWaitForFences(gpu.device, 1u, &fence, VK_TRUE, 5'000'000'000ull);
    vkDestroyFence(gpu.device, fence, nullptr);
    return r;
}

// The mip tail's bind, if the image has a mip tail; none if it has not (this GPU makes no sparse image: make.out, case 3).
std::vector<VkSparseMemoryBind> Tail(const Layout& l, VkDeviceMemory memory, VkDeviceSize offset)
{
    if (l.sparse.imageMipTailFirstLod >= kMips) return {};
    VkSparseMemoryBind b{};
    b.resourceOffset = l.sparse.imageMipTailOffset;
    b.size = l.sparse.imageMipTailSize;
    b.memory = memory;
    b.memoryOffset = offset;
    return {b};
}

// What the device says: the sparse features, the sparse properties, and each format's tile.
void Device()
{
    Gpu gpu(true, false);
    VkPhysicalDeviceFeatures f;
    vkGetPhysicalDeviceFeatures(gpu.physical, &f);
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(gpu.physical, &p);
    std::printf("    %s, Vulkan %u.%u.%u\n", p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion), VK_API_VERSION_MINOR(p.apiVersion),
                VK_API_VERSION_PATCH(p.apiVersion));
    std::printf("    features: sparseBinding %u, sparseResidencyImage2D %u,\n", f.sparseBinding, f.sparseResidencyImage2D);
    std::printf("              sparseResidencyAliased %u, shaderResourceResidency %u\n", f.sparseResidencyAliased,
                f.shaderResourceResidency);
    std::printf("    properties: residencyStandard2DBlockShape %u, residencyAlignedMipSize %u,\n",
                p.sparseProperties.residencyStandard2DBlockShape, p.sparseProperties.residencyAlignedMipSize);
    std::printf("                residencyNonResidentStrict %u\n", p.sparseProperties.residencyNonResidentStrict);
    std::printf("    sparseAddressSpaceSize %llu bytes\n", (unsigned long long)p.limits.sparseAddressSpaceSize);
    uint32_t families = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical, &families, nullptr);
    std::vector<VkQueueFamilyProperties> fam(families);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical, &families, fam.data());
    std::printf("    queue families: %u; family 0 can bind sparse memory: %s\n", families, (fam[0].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT) ? "yes" : "no");
}

void Formats()
{
    Gpu gpu(true, false);
    for (VkFormat format : {VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT,
                            VK_FORMAT_R32G32B32A32_SFLOAT})
    {
        uint32_t n = 0u;
        vkGetPhysicalDeviceSparseImageFormatProperties(gpu.physical, format, VK_IMAGE_TYPE_2D, VK_SAMPLE_COUNT_1_BIT,
                                                       VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_OPTIMAL, &n, nullptr);
        if (n == 0u) { std::printf("    %-21s not supported as a sparse image\n", FormatName(format)); continue; }
        std::vector<VkSparseImageFormatProperties> props(n);
        vkGetPhysicalDeviceSparseImageFormatProperties(gpu.physical, format, VK_IMAGE_TYPE_2D, VK_SAMPLE_COUNT_1_BIT,
                                                       VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_OPTIMAL, &n, props.data());
        std::printf("    %-21s tile %u x %u texels; flags%s\n", FormatName(format), props[0].imageGranularity.width,
                    props[0].imageGranularity.height, Flags(props[0].flags).c_str());
    }
}

void Requirements()
{
    Gpu gpu;
    const VkImage image = MakeSparse(gpu, false);
    const Layout l = LayoutOf(gpu, image);
    std::printf("    memory: %llu bytes, alignment %llu\n", (unsigned long long)l.memory.size, (unsigned long long)l.memory.alignment);
    const VkSparseImageMemoryRequirements& s = l.sparse;
    std::printf("    sparse requirements: %u; tile %u x %u; flags%s\n", l.count, s.formatProperties.imageGranularity.width,
                s.formatProperties.imageGranularity.height, Flags(s.formatProperties.flags).c_str());
    std::printf("    mip tail: from level %u, %llu bytes at resource offset %llu\n", s.imageMipTailFirstLod,
                (unsigned long long)s.imageMipTailSize, (unsigned long long)s.imageMipTailOffset);
    const uint32_t tw = s.formatProperties.imageGranularity.width, th = s.formatProperties.imageGranularity.height;
    uint64_t tiles = 0u;
    for (uint32_t m = 0; m < kMips; ++m)
    {
        const uint32_t w = std::max(kW >> m, 1u), h = std::max(kH >> m, 1u);
        if (m < s.imageMipTailFirstLod)
        {
            const uint32_t x = (w + tw - 1u) / tw, y = (h + th - 1u) / th;
            tiles += uint64_t(x) * y;
            std::printf("    level %u: %4u x %-3u  %u x %u tiles\n", m, w, h, x, y);
        }
        else
            std::printf("    level %u: %4u x %-3u  in the mip tail\n", m, w, h);
    }
    std::printf("    %llu tiles x %llu bytes + the tail's %llu = %llu bytes\n", (unsigned long long)tiles,
                (unsigned long long)l.memory.alignment, (unsigned long long)s.imageMipTailSize,
                (unsigned long long)(tiles * l.memory.alignment + s.imageMipTailSize));
    vkDestroyImage(gpu.device, image, nullptr);
}

const char* kProbe = R"(#version 450
#extension GL_ARB_sparse_texture2 : require
layout(local_size_x = 1) in;
layout(set = 0, binding = 0) uniform sampler2D image;
layout(set = 0, binding = 1) buffer Out { uvec2 o[]; };
layout(set = 0, binding = 2) readonly buffer Probes { ivec4 at[]; };
void main()
{
    const uint k = gl_GlobalInvocationID.x;
    vec4 texel = vec4(0.0);
    const int code = sparseTexelFetchARB(image, at[k].xy, at[k].z, texel);
    o[k] = uvec2(packUnorm4x8(texel), sparseTexelsResidentARB(code) ? 1u : 0u);
}
)";

struct HostBuffer
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    void* mapped{};
    HostBuffer(const Gpu& g, VkDeviceSize size, VkBufferUsageFlags usage) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = size;
        bi.usage = usage;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &mapped);
    }
    ~HostBuffer()
    {
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

struct Fill
{
    VkOffset2D at;
    VkExtent2D size;
    uint32_t rgba;   // packed as packUnorm4x8 packs: red in the low byte
};

// Copies each fill into its region of level 0 (every other texel left as it was), then reads each probe {x, y, lod}
// with sparseTexelFetchARB: what it found, and whether the texel was resident.
std::vector<std::pair<uint32_t, bool>> Probe(const Gpu& gpu, VkImage image, const std::vector<Fill>& fills,
                                             const std::vector<std::array<int32_t, 4>>& probes)
{
    VkDeviceSize bytes = 4u;
    for (const Fill& f : fills) bytes += VkDeviceSize(f.size.width) * f.size.height * 4u;
    HostBuffer staging(gpu, bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    HostBuffer out(gpu, probes.size() * 8u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    HostBuffer at(gpu, probes.size() * 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    std::memcpy(at.mapped, probes.data(), probes.size() * 16u);
    std::memset(out.mapped, 0xEE, probes.size() * 8u);
    std::vector<VkBufferImageCopy> regions;
    VkDeviceSize offset = 0u;
    for (const Fill& f : fills)
    {
        auto* p = static_cast<uint32_t*>(staging.mapped) + offset / 4u;
        for (uint32_t i = 0; i < f.size.width * f.size.height; ++i) p[i] = f.rgba;
        VkBufferImageCopy c{};
        c.bufferOffset = offset;
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        c.imageOffset = {f.at.x, f.at.y, 0};
        c.imageExtent = {f.size.width, f.size.height, 1u};
        regions.push_back(c);
        offset += VkDeviceSize(f.size.width) * f.size.height * 4u;
    }
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = VK_FORMAT_R8G8B8A8_UNORM;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, kMips, 0u, 1u};
    VkImageView view{};
    vkCreateImageView(gpu.device, &vi, nullptr, &view);
    VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    si.maxLod = float(kMips);
    VkSampler sampler{};
    vkCreateSampler(gpu.device, &si, nullptr, &sampler);
    VkDescriptorSetLayoutBinding bind[3] = {
        {0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 3u;
    li.pBindings = bind;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 2u;
    dpi.pPoolSizes = sizes;
    VkDescriptorPool pool{};
    vkCreateDescriptorPool(gpu.device, &dpi, nullptr, &pool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = pool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(gpu.device, &dai, &set);
    VkDescriptorImageInfo ii{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorBufferInfo bo{out.buffer, 0u, VK_WHOLE_SIZE}, ba{at.buffer, 0u, VK_WHOLE_SIZE};
    VkWriteDescriptorSet w[3]{};
    for (uint32_t k = 0; k < 3u; ++k)
    {
        w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[k].dstSet = set;
        w[k].dstBinding = k;
        w[k].descriptorCount = 1u;
        w[k].descriptorType = k == 0u ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    }
    w[0].pImageInfo = &ii;
    w[1].pBufferInfo = &bo;
    w[2].pBufferInfo = &ba;
    vkUpdateDescriptorSets(gpu.device, 3u, w, 0u, nullptr);
    const std::vector<uint32_t> words = CompileWith(kProbe, {});
    VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    mci.codeSize = words.size() * 4u;
    mci.pCode = words.data();
    VkShaderModule module{};
    vkCreateShaderModule(gpu.device, &mci, nullptr, &module);
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    cpi.layout = layout;
    VkPipeline pipeline{};
    vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    VkCommandPool cpool{};
    vkCreateCommandPool(gpu.device, &pci, nullptr, &cpool);
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = cpool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(gpu.device, &cai, &cb);
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &begin);
    VkImageMemoryBarrier toDst{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    toDst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toDst.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    toDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toDst.srcQueueFamilyIndex = toDst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    toDst.image = image;
    toDst.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, kMips, 0u, 1u};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0u, 0u, nullptr, 0u, nullptr, 1u, &toDst);
    if (!regions.empty())
        vkCmdCopyBufferToImage(cb, staging.buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(regions.size()), regions.data());
    VkImageMemoryBarrier toRead = toDst;
    toRead.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    toRead.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    toRead.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    toRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0u, 0u, nullptr, 0u, nullptr, 1u, &toRead);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
    vkCmdDispatch(cb, uint32_t(probes.size()), 1u, 1u);
    VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &host, 0u, nullptr, 0u, nullptr);
    vkEndCommandBuffer(cb);
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1u;
    submit.pCommandBuffers = &cb;
    vkQueueSubmit(gpu.queue, 1u, &submit, VK_NULL_HANDLE);
    vkQueueWaitIdle(gpu.queue);
    std::vector<std::pair<uint32_t, bool>> found;
    const auto* o = static_cast<const uint32_t*>(out.mapped);
    for (size_t k = 0; k < probes.size(); ++k) found.emplace_back(o[2 * k], o[2 * k + 1] != 0u);
    vkDestroyCommandPool(gpu.device, cpool, nullptr);
    vkDestroyPipeline(gpu.device, pipeline, nullptr);
    vkDestroyShaderModule(gpu.device, module, nullptr);
    vkDestroyDescriptorPool(gpu.device, pool, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    vkDestroySampler(gpu.device, sampler, nullptr);
    vkDestroyImageView(gpu.device, view, nullptr);
    return found;
}

constexpr uint32_t kRed = 0xFF0000FFu, kGreen = 0xFF00FF00u, kBlue = 0xFFFF0000u;

char Letter(uint32_t rgba)
{
    if (rgba == kRed) return 'R';
    if (rgba == kGreen) return 'G';
    if (rgba == kBlue) return 'B';
    if (rgba == 0u) return '0';
    return '?';
}

std::vector<std::array<int32_t, 4>> TileCentres()
{
    std::vector<std::array<int32_t, 4>> probes;
    for (int32_t y = 0; y < 5; ++y)
        for (int32_t x = 0; x < 8; ++x) probes.push_back({x * 128 + 64, y * 128 + 64, 0, 0});
    return probes;
}

void PrintTiles(const std::vector<std::pair<uint32_t, bool>>& found)
{
    for (uint32_t y = 0; y < 5u; ++y)
    {
        std::string row;
        for (uint32_t x = 0; x < 8u; ++x)
        {
            const auto& [rgba, resident] = found[y * 8u + x];
            row += std::string(" ") + Letter(rgba) + (resident ? '+' : '-');
        }
        std::printf("    level 0, tile row %u:%s\n", y, row.c_str());
    }
}

void Residency()
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    const VkImage image = MakeSparse(gpu, false);
    const Layout l = LayoutOf(gpu, image);
    const VkDeviceSize page = l.memory.alignment;
    const VkDeviceMemory memory = Allocate(gpu, l, 2u * page + l.sparse.imageMipTailSize);
    const VkResult r = Bind(gpu, image, {Tile(0u, 0u, 0u, memory, 0u), Tile(7u, 4u, 0u, memory, page, 104u, 88u)},
                            Tail(l, memory, 2u * page));
    std::printf("    bound tile (0, 0), and tile (7, 4) as 104 x 88: %s\n", Name(r));
    std::vector<std::array<int32_t, 4>> probes = TileCentres();
    for (int32_t lod = 1; lod < int32_t(kMips); ++lod) probes.push_back({0, 0, lod, 0});
    const auto found = Probe(gpu, image, {{{0, 0}, {128u, 128u}, kRed}, {{896, 512}, {104u, 88u}, kGreen}, {{128, 0}, {128u, 128u}, kBlue}},
                             probes);
    std::printf("    filled: tile (0, 0) red, tile (7, 4) green, tile (1, 0), not bound, blue\n");
    PrintTiles(found);
    std::string levels;
    for (uint32_t lod = 1; lod < kMips; ++lod)
        levels += " " + std::to_string(lod) + (found[40u + lod - 1u].second ? "+" : "-");
    std::printf("    texel (0, 0) of levels 1 to 9, resident or not:%s\n", levels.c_str());
    uint32_t unboundOther = 0u;
    for (size_t k = 0; k < 40u; ++k)
        if (!found[k].second && found[k].first != 0u) ++unboundOther;
    std::printf("    tiles not resident that read as anything but 0: %u\n", unboundOther);
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, memory, nullptr);
    Said(mark);
}

void Unbind()
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    const VkImage image = MakeSparse(gpu, false);
    const Layout l = LayoutOf(gpu, image);
    const VkDeviceMemory memory = Allocate(gpu, l, l.memory.alignment + l.sparse.imageMipTailSize);
    Bind(gpu, image, {Tile(0u, 0u, 0u, memory, 0u)}, Tail(l, memory, l.memory.alignment));
    const VkResult r = Bind(gpu, image, {Tile(0u, 0u, 0u, VK_NULL_HANDLE, 0u)}, {});
    std::printf("    tile (0, 0) bound, then bound to VK_NULL_HANDLE: %s\n", Name(r));
    const auto found = Probe(gpu, image, {}, {{64, 64, 0, 0}});
    std::printf("    tile (0, 0) after: %s\n", found[0].second ? "resident" : "not resident");
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, memory, nullptr);
    Said(mark);
}

void Aliased(bool flag, bool feature = true)
{
    Gpu gpu(feature);
    const size_t mark = g_ids.size();
    const VkImage image = MakeSparse(gpu, flag);
    const Layout l = LayoutOf(gpu, image);
    const VkDeviceMemory memory = Allocate(gpu, l, l.memory.alignment + l.sparse.imageMipTailSize);
    const VkResult r = Bind(gpu, image, {Tile(1u, 0u, 0u, memory, 0u), Tile(2u, 0u, 0u, memory, 0u)},
                            Tail(l, memory, l.memory.alignment));
    std::printf("    tiles (1, 0) and (2, 0) bound to the same page: %s\n", Name(r));
    const auto found = Probe(gpu, image, {{{128, 0}, {128u, 128u}, kBlue}}, {{192, 64, 0, 0}, {320, 64, 0, 0}});
    std::printf("    tile (1, 0) filled blue; tile (1, 0) reads %c, tile (2, 0) reads %c\n", Letter(found[0].first), Letter(found[1].first));
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, memory, nullptr);
    Said(mark);
}

// One wrong bind, in a new device: what vkQueueBindSparse returned, and what the layer said.
void Wrong(VkSparseImageMemoryBind (*make)(VkDeviceMemory, VkDeviceSize page), VkDeviceSize pages)
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    const VkImage image = MakeSparse(gpu, false);
    const Layout l = LayoutOf(gpu, image);
    const VkDeviceMemory memory = Allocate(gpu, l, pages * l.memory.alignment);
    const VkResult r = Bind(gpu, image, {make(memory, l.memory.alignment)}, {});
    std::printf("    vkQueueBindSparse: %s\n", Name(r));
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, memory, nullptr);
    Said(mark);
}
} // namespace

int main()
{
    Case("1. the device:", [] { Device(); });
    Case("2. the tile of each format, as a 2D sampled image:", [] { Formats(); });
    Case("3. a sparse 1000 x 600 R8G8B8A8_UNORM image, 10 levels:", [] { Requirements(); });
    {
        const Gpu asked(true, false);
        VkPhysicalDeviceFeatures f;
        vkGetPhysicalDeviceFeatures(asked.physical, &f);
        if (!f.sparseBinding || !f.sparseResidencyImage2D)
        {
            std::printf("4 to 9: not run. Each binds tiles of a sparse image, and the device lacks\n"
                        "    sparseBinding or sparseResidencyImage2D (1. above).\n");
            return 0;
        }
    }
    Case("4. two tiles of level 0 bound; a shader reads each tile's centre:", [] { Residency(); }, 60u);
    Case("5. a tile bound, then unbound:", [] { Unbind(); }, 60u);
    Case("6. two tiles on one page, the image made with SPARSE_ALIASED:", [] { Aliased(true); }, 60u);
    Case("7. the same, the image made without it:", [] { Aliased(false); }, 60u);
    Case("8. the same, the device made without sparseResidencyAliased:", [] { Aliased(false, false); }, 60u);
    std::printf("9. one batch each: seven break a rule, and one (9c) keeps to the rules:\n");
    Case("9a. memoryOffset 4096, not a multiple of the page:",
         [] { Wrong([](VkDeviceMemory m, VkDeviceSize) { return Tile(0u, 0u, 0u, m, 4096u); }, 2u); });
    Case("9b. tile (8, 0), outside the image:", [] { Wrong([](VkDeviceMemory m, VkDeviceSize) { return Tile(8u, 0u, 0u, m, 0u); }, 1u); });
    Case("9c. tile (7, 0), the edge, as a whole 128 x 128, which 01108 allows:",
         [] { Wrong([](VkDeviceMemory m, VkDeviceSize) { return Tile(7u, 0u, 0u, m, 0u); }, 1u); });
    Case("9d. a tile at texel 64, not on a tile's corner:", [] {
        Wrong([](VkDeviceMemory m, VkDeviceSize) {
            VkSparseImageMemoryBind b = Tile(0u, 0u, 0u, m, 0u);
            b.offset.x = 64;
            return b;
        }, 1u);
    });
    Case("9e. a tile 64 x 128, inside the image, not reaching its edge:",
         [] { Wrong([](VkDeviceMemory m, VkDeviceSize) { return Tile(0u, 0u, 0u, m, 0u, 64u, 128u); }, 1u); });
    Case("9f. a page that starts at the end of the memory, in memory of 1 page:",
         [] { Wrong([](VkDeviceMemory m, VkDeviceSize page) { return Tile(0u, 0u, 0u, m, page); }, 1u); });
    Case("9g. a page that starts inside the memory and runs past its end:", [] {
        Gpu gpu;
        const size_t mark = g_ids.size();
        const VkImage image = MakeSparse(gpu, false);
        const Layout l = LayoutOf(gpu, image);
        const VkDeviceMemory memory = Allocate(gpu, l, l.memory.alignment + l.memory.alignment / 2u);
        const VkResult r = Bind(gpu, image, {Tile(0u, 0u, 0u, memory, l.memory.alignment)}, {});
        std::printf("    memory of 1.5 pages, the page at %llu: vkQueueBindSparse: %s\n", (unsigned long long)l.memory.alignment, Name(r));
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
        Said(mark);
    });
    Case("9h. tile (0, 0) bound twice in one batch, to two pages:", [] {
        Gpu gpu;
        const size_t mark = g_ids.size();
        const VkImage image = MakeSparse(gpu, false);
        const Layout l = LayoutOf(gpu, image);
        const VkDeviceMemory memory = Allocate(gpu, l, 2u * l.memory.alignment);
        const VkResult r = Bind(gpu, image, {Tile(0u, 0u, 0u, memory, 0u), Tile(0u, 0u, 0u, memory, l.memory.alignment)}, {});
        std::printf("    vkQueueBindSparse: %s\n", Name(r));
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
        Said(mark);
    });
    return 0;
}
