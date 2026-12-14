// Lesson 76's measurements, in plain Vulkan with the validation layer: a sparse 256 x 256 image of 9 levels with only
// levels 2 to 8 bound (a level in the GPU's mip tail is bound with the whole tail), each filled with a colour of its
// own, sampled by a compute shader at levels of detail from 0 to 3.5: with textureLod, with sparseTextureLodARB and its
// residency code, and with the sampler's minLod at 2.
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

    explicit Gpu(bool aliasing = true)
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
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
    }
    ~Gpu()
    {
        vkDeviceWaitIdle(device);
        vkDestroyDevice(device, nullptr);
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



constexpr uint32_t kW = 256u, kH = 256u, kMips = 9u;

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

// The mip tail's bind, if the image has a mip tail; none if it has not.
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

const char* kProbe = R"(#version 450
#extension GL_ARB_sparse_texture2 : require
layout(local_size_x = 1) in;
layout(set = 0, binding = 0) uniform sampler2D image;
layout(set = 0, binding = 1) buffer Out { uvec2 o[]; };
layout(set = 0, binding = 2) readonly buffer Probes { vec4 at[]; };   // u, v, the level of detail, the way
void main()
{
    const uint k = gl_GlobalInvocationID.x;
    vec4 texel = vec4(0.0);
    uint resident = 2u;                                   // 2: not asked
    if (at[k].w == 0.0)
        texel = textureLod(image, at[k].xy, at[k].z);
    else
    {
        const int code = sparseTextureLodARB(image, at[k].xy, at[k].z, texel);
        resident = sparseTexelsResidentARB(code) ? 1u : 0u;
    }
    o[k] = uvec2(packUnorm4x8(texel), resident);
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
    uint32_t level{0u};
};

// Copies each fill into its region of level 0 (every other texel left as it was), then reads each probe {x, y, lod}
// with sparseTexelFetchARB: what it found, and whether the texel was resident.
// Copies each fill into its region of its level, then reads each probe {u, v, lod, way}: way 0 textureLod, way 1
// sparseTextureLodARB; what it found, and the residency (2 when not asked). @p minLod is the sampler's.
std::vector<std::pair<uint32_t, uint32_t>> Probe(const Gpu& gpu, VkImage image, const std::vector<Fill>& fills,
                                                 const std::vector<std::array<float, 4>>& probes, float minLod, bool linear)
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
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, f.level, 0u, 1u};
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
    si.magFilter = si.minFilter = VK_FILTER_NEAREST;
    si.mipmapMode = linear ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;   // linear: two levels read
    si.minLod = minLod;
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
    std::vector<std::pair<uint32_t, uint32_t>> found;
    const auto* o = static_cast<const uint32_t*>(out.mapped);
    for (size_t k = 0; k < probes.size(); ++k) found.emplace_back(o[2 * k], o[2 * k + 1]);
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


// Level k's colour: red 20 + 25k, green 200, blue 100 - 10k.
uint32_t LevelColour(uint32_t k) { return (20u + 25u * k) | 200u << 8 | (100u - 10u * k) << 16 | 255u << 24; }

std::string Say(uint32_t rgba)
{
    for (uint32_t k = 0; k < kMips; ++k)
        if (rgba == LevelColour(k)) return "level " + std::to_string(k) + "'s colour";
    char t[64];
    std::snprintf(t, sizeof t, "rgba(%u, %u, %u, %u)", rgba & 255u, (rgba >> 8) & 255u, (rgba >> 16) & 255u, rgba >> 24);
    return t;
}

// Levels 2 to 8 bound and filled, each with its colour; 0 and 1 not bound. Each level of detail asked both ways.
void Sample(float minLod, bool linear)
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    const VkImage image = MakeSparse(gpu, false);
    const Layout l = LayoutOf(gpu, image);
    const VkDeviceSize page = l.memory.alignment;
    const uint32_t tail = l.sparse.imageMipTailFirstLod;   // levels from here on are bound whole, as one range
    if (tail < 2u)
    {
        std::printf("    the mip tail starts at level %u: levels 0 and 1 cannot be left without memory alone\n", tail);
        return;
    }
    const uint32_t tiled = std::min(tail, kMips) - 2u;   // levels 2 up to the tail: one tile each
    const VkDeviceSize tailBytes = (l.sparse.imageMipTailSize + page - 1u) / page * page;
    const VkDeviceMemory memory = Allocate(gpu, l, tiled * page + (tail < kMips ? tailBytes : 0u));
    std::vector<VkSparseImageMemoryBind> binds;
    std::vector<Fill> fills;
    for (uint32_t level = 2; level < kMips; ++level)
    {
        const uint32_t side = std::max(kW >> level, 1u);
        if (level < tail) binds.push_back(Tile(0u, 0u, level, memory, (level - 2u) * page, side, side));
        fills.push_back({{0, 0}, {side, side}, LevelColour(level), level});
    }
    const VkResult r = Bind(gpu, image, binds, Tail(l, memory, tiled * page));
    std::printf("    levels 2 to 8 bound, 0 and 1 not: %s; tiles of %u x %u, %llu KiB a page; mip tail from level %u, %llu KiB\n",
                Name(r), l.sparse.formatProperties.imageGranularity.width, l.sparse.formatProperties.imageGranularity.height,
                static_cast<unsigned long long>(page / 1024u), tail,
                static_cast<unsigned long long>(l.sparse.imageMipTailSize / 1024u));
    std::vector<std::array<float, 4>> probes;
    const float lods[] = {0.0f, 1.0f, 1.5f, 1.9f, 2.0f, 2.1f, 2.5f, 3.0f, 3.5f};
    for (float lod : lods)
        for (float way : {0.0f, 1.0f}) probes.push_back({0.5f, 0.5f, lod, way});
    const auto found = Probe(gpu, image, fills, probes, minLod, linear);
    for (size_t k = 0; k < std::size(lods); ++k)
    {
        const auto& plain = found[2 * k];
        const auto& sparse = found[2 * k + 1];
        std::printf("    lod %.1f: textureLod %s;\n              sparse %s, %s\n", lods[k], Say(plain.first).c_str(), Say(sparse.first).c_str(),
                    sparse.second == 1u ? "resident" : "not resident");
    }
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, memory, nullptr);
    Said(mark);
}
} // namespace

int main()
{
    {
        Gpu gpu;
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(gpu.physical, &p);
        std::printf("the GPU: %s; residencyNonResidentStrict %u\n", p.deviceName,
                    p.sparseProperties.residencyNonResidentStrict);
    }
    std::printf("level k's colour: rgb(20 + 25k, 200, 100 - 10k)\n");
    Case("1. linear between levels, the sampler's minLod 0:", [] { Sample(0.0f, true); }, 60u);
    Case("2. the same, the sampler's minLod 2, the first level bound:", [] { Sample(2.0f, true); }, 60u);
    Case("3. the nearest level, the sampler's minLod 0:", [] { Sample(0.0f, false); }, 60u);
    return 0;
}
