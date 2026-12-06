// shadertool.cpp — Vulkan setup, geometry, and GLSL compilation.
#include "shadertool.hpp"

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <stdexcept>
#include <cmath>
#include <array>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include "../third_party/stb_image.h"

namespace st {

// =============================================================================
// Error handling
// =============================================================================
const char* result_name(VkResult r) {
    switch (r) {
        case VK_SUCCESS: return "VK_SUCCESS";
        case VK_NOT_READY: return "VK_NOT_READY";
        case VK_TIMEOUT: return "VK_TIMEOUT";
        case VK_INCOMPLETE: return "VK_INCOMPLETE";
        case VK_SUBOPTIMAL_KHR: return "VK_SUBOPTIMAL_KHR";
        case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
        case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
        case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
        case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
        case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
        case VK_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER";
        case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
        case VK_ERROR_OUT_OF_DATE_KHR: return "VK_ERROR_OUT_OF_DATE_KHR";
        case VK_ERROR_FORMAT_NOT_SUPPORTED: return "VK_ERROR_FORMAT_NOT_SUPPORTED";
        default: return "VK_ERROR_<unmapped>";
    }
}

void check(VkResult r, const char* what) {
    if (r != VK_SUCCESS) {
        std::string msg = std::string(what) + " failed: " + result_name(r);
        throw std::runtime_error(msg);
    }
}

// =============================================================================
// Memory
// =============================================================================
uint32_t Context::find_memory_type(uint32_t type_bits, VkMemoryPropertyFlags want) const {
    for (uint32_t i = 0; i < mem_props.memoryTypeCount; ++i) {
        const bool type_ok = (type_bits & (1u << i)) != 0;
        const bool flags_ok = (mem_props.memoryTypes[i].propertyFlags & want) == want;
        if (type_ok && flags_ok) return i;
    }
    throw std::runtime_error("no memory type satisfies the requested properties");
}

static void alloc_and_bind_buffer(const Context& ctx, VkBuffer buf,
                                  VkMemoryPropertyFlags props, VkDeviceMemory* out) {
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(ctx.device, buf, &req);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits, props);
    check(vkAllocateMemory(ctx.device, &ai, nullptr, out), "vkAllocateMemory(buffer)");
    check(vkBindBufferMemory(ctx.device, buf, *out, 0), "vkBindBufferMemory");
}

// =============================================================================
// Teardown
// =============================================================================
void Context::destroy() {
    if (device) { vkDestroyDevice(device, nullptr); device = VK_NULL_HANDLE; }
    if (surface) { vkDestroySurfaceKHR(instance, surface, nullptr); surface = VK_NULL_HANDLE; }
    if (debug) {
        auto fn = (PFN_vkDestroyDebugUtilsMessengerEXT)
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
        if (fn) fn(instance, debug, nullptr);
        debug = VK_NULL_HANDLE;
    }
    if (instance) { vkDestroyInstance(instance, nullptr); instance = VK_NULL_HANDLE; }
}

void RenderTarget::destroy(VkDevice dev) {
    if (color_view) vkDestroyImageView(dev, color_view, nullptr);
    if (color) vkDestroyImage(dev, color, nullptr);
    if (color_mem) vkFreeMemory(dev, color_mem, nullptr);
    if (depth_view) vkDestroyImageView(dev, depth_view, nullptr);
    if (depth) vkDestroyImage(dev, depth, nullptr);
    if (depth_mem) vkFreeMemory(dev, depth_mem, nullptr);
    *this = RenderTarget{};
}

void Swapchain::destroy(VkDevice dev) {
    if (depth_view) vkDestroyImageView(dev, depth_view, nullptr);
    if (depth) vkDestroyImage(dev, depth, nullptr);
    if (depth_mem) vkFreeMemory(dev, depth_mem, nullptr);
    for (auto v : views) vkDestroyImageView(dev, v, nullptr);
    views.clear();
    images.clear();
    if (swapchain) vkDestroySwapchainKHR(dev, swapchain, nullptr);
    swapchain = VK_NULL_HANDLE;
    depth = VK_NULL_HANDLE; depth_mem = VK_NULL_HANDLE; depth_view = VK_NULL_HANDLE;
}

void Texture::destroy(VkDevice dev) {
    if (sampler) vkDestroySampler(dev, sampler, nullptr);
    if (view) vkDestroyImageView(dev, view, nullptr);
    if (image) vkDestroyImage(dev, image, nullptr);
    if (memory) vkFreeMemory(dev, memory, nullptr);
    *this = Texture{};
}

void TextureBinding::destroy(VkDevice dev) {
    // The set is freed with the pool; destroying it separately is not required.
    if (pool) vkDestroyDescriptorPool(dev, pool, nullptr);
    if (layout) vkDestroyDescriptorSetLayout(dev, layout, nullptr);
    *this = TextureBinding{};
}

void Mesh::destroy(VkDevice dev) {
    if (vbo) vkDestroyBuffer(dev, vbo, nullptr);
    if (vbo_mem) vkFreeMemory(dev, vbo_mem, nullptr);
    if (ibo) vkDestroyBuffer(dev, ibo, nullptr);
    if (ibo_mem) vkFreeMemory(dev, ibo_mem, nullptr);
    *this = Mesh{};
}

// =============================================================================
// Geometry
// =============================================================================
static void upload_buffer(const Context& ctx, const void* data, VkDeviceSize size,
                          VkBufferUsageFlags usage, VkBuffer* buf, VkDeviceMemory* mem) {
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = size;
    bi.usage = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateBuffer(ctx.device, &bi, nullptr, buf), "vkCreateBuffer");
    alloc_and_bind_buffer(ctx, *buf,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, mem);
    void* p = nullptr;
    check(vkMapMemory(ctx.device, *mem, 0, size, 0, &p), "vkMapMemory");
    std::memcpy(p, data, static_cast<size_t>(size));
    vkUnmapMemory(ctx.device, *mem);
}

static Mesh build_mesh(const Context& ctx, const std::vector<Vertex>& verts,
                       const std::vector<uint32_t>& indices) {
    Mesh m;
    upload_buffer(ctx, verts.data(), sizeof(Vertex) * verts.size(),
                  VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &m.vbo, &m.vbo_mem);
    upload_buffer(ctx, indices.data(), sizeof(uint32_t) * indices.size(),
                  VK_BUFFER_USAGE_INDEX_BUFFER_BIT, &m.ibo, &m.ibo_mem);
    m.index_count = static_cast<uint32_t>(indices.size());
    m.uses_vertex_input = true;
    return m;
}

// The fullscreen "quad" is really a single oversized triangle generated from
// gl_VertexIndex in the vertex shader. No buffers, no vertex input state.
Mesh make_quad(const Context&) {
    Mesh m;
    m.index_count = 3;
    m.uses_vertex_input = false;
    return m;
}

// An indexed mesh from a file, in the format Lessons 91 and 92 ship:
//   uint32 vertexCount, triangleCount; float positions[vc][3]; uint32 indices[tc][3]
// Normals and UVs are zero: this is for comparing pipelines on identical
// geometry, not for lighting.
Mesh make_mesh_from_file(const Context& ctx, const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("cannot open --geometry-file: " + path);
    uint32_t nv = 0, nt = 0;
    f.read(reinterpret_cast<char*>(&nv), 4);
    f.read(reinterpret_cast<char*>(&nt), 4);
    if (!f || nv == 0 || nt == 0) throw std::runtime_error("--geometry-file has no geometry: " + path);
    std::vector<float> p(size_t(nv) * 3);
    f.read(reinterpret_cast<char*>(p.data()), std::streamsize(p.size() * 4));
    std::vector<uint32_t> idx(size_t(nt) * 3);
    f.read(reinterpret_cast<char*>(idx.data()), std::streamsize(idx.size() * 4));
    if (!f) throw std::runtime_error("--geometry-file is truncated: " + path);
    std::vector<Vertex> verts(nv);
    for (uint32_t i = 0; i < nv; ++i)
        verts[i] = Vertex{{p[i * 3], p[i * 3 + 1], p[i * 3 + 2]}, {0, 0, 0}, {0, 0}};
    return build_mesh(ctx, verts, idx);
}

Mesh make_cube(const Context& ctx) {
    // 24 vertices (4 per face) so each face gets its own flat normal.
    const float p[8][3] = {
        {-1,-1,-1},{ 1,-1,-1},{ 1, 1,-1},{-1, 1,-1},
        {-1,-1, 1},{ 1,-1, 1},{ 1, 1, 1},{-1, 1, 1},
    };
    const int face[6][4] = {
        {4,5,6,7}, {1,0,3,2}, {0,4,7,3}, {5,1,2,6}, {3,7,6,2}, {0,1,5,4},
    };
    const float n[6][3] = {
        {0,0,1}, {0,0,-1}, {-1,0,0}, {1,0,0}, {0,1,0}, {0,-1,0},
    };
    std::vector<Vertex> verts;
    std::vector<uint32_t> idx;
    for (int f = 0; f < 6; ++f) {
        const uint32_t base = static_cast<uint32_t>(verts.size());
        const float uv[4][2] = {{0,0},{1,0},{1,1},{0,1}};
        for (int c = 0; c < 4; ++c) {
            Vertex v{};
            std::memcpy(v.pos, p[face[f][c]], sizeof(v.pos));
            std::memcpy(v.normal, n[f], sizeof(v.normal));
            v.uv[0] = uv[c][0]; v.uv[1] = uv[c][1];
            verts.push_back(v);
        }
        idx.insert(idx.end(), {base+0, base+1, base+2, base+2, base+3, base+0});
    }
    return build_mesh(ctx, verts, idx);
}

Mesh make_plane(const Context& ctx) {
    std::vector<Vertex> verts = {
        {{-1,0,-1},{0,1,0},{0,0}},
        {{ 1,0,-1},{0,1,0},{1,0}},
        {{ 1,0, 1},{0,1,0},{1,1}},
        {{-1,0, 1},{0,1,0},{0,1}},
    };
    std::vector<uint32_t> idx = {0,1,2, 2,3,0};
    return build_mesh(ctx, verts, idx);
}

Mesh make_sphere(const Context& ctx, uint32_t rings, uint32_t sectors) {
    if (rings < 2) rings = 2;
    if (sectors < 3) sectors = 3;
    std::vector<Vertex> verts;
    std::vector<uint32_t> idx;
    const float PI = 3.14159265358979323846f;

    for (uint32_t r = 0; r <= rings; ++r) {
        const float v = static_cast<float>(r) / static_cast<float>(rings);
        const float phi = v * PI;               // 0..pi, from +Y pole down
        for (uint32_t s = 0; s <= sectors; ++s) {
            const float u = static_cast<float>(s) / static_cast<float>(sectors);
            const float theta = u * 2.0f * PI;
            const float x = std::sin(phi) * std::cos(theta);
            const float y = std::cos(phi);
            const float z = std::sin(phi) * std::sin(theta);
            Vertex vert{};
            vert.pos[0] = x; vert.pos[1] = y; vert.pos[2] = z;
            // Unit sphere centred at the origin, so the normal is the position.
            vert.normal[0] = x; vert.normal[1] = y; vert.normal[2] = z;
            vert.uv[0] = u; vert.uv[1] = v;
            verts.push_back(vert);
        }
    }
    const uint32_t stride = sectors + 1;
    for (uint32_t r = 0; r < rings; ++r) {
        for (uint32_t s = 0; s < sectors; ++s) {
            const uint32_t a = r * stride + s;
            const uint32_t b = a + stride;
            idx.insert(idx.end(), {a, b, a + 1, a + 1, b, b + 1});
        }
    }
    return build_mesh(ctx, verts, idx);
}

// =============================================================================
// Textures
// =============================================================================
namespace {

// Records a layout transition. Kept local because shadertool only ever needs
// the three transitions an upload uses.
void transition_for_upload(VkCommandBuffer cmd, VkImage image, uint32_t mipLevels,
                           VkImageLayout from, VkImageLayout to,
                           VkAccessFlags srcAccess, VkAccessFlags dstAccess,
                           VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
                           uint32_t baseMip = 0, uint32_t levelCount = 0) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, baseMip,
                          levelCount ? levelCount : mipLevels, 0, 1};
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &b);
}

} // namespace

VkSamplerAddressMode address_mode_from_name(const std::string& name) {
    if (name == "repeat")      return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    if (name == "mirror")      return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    if (name == "clamp")       return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (name == "border")      return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    if (name == "mirrorclamp") return VK_SAMPLER_ADDRESS_MODE_MIRROR_CLAMP_TO_EDGE;
    throw std::runtime_error("unknown address mode '" + name +
                             "': use repeat, mirror, clamp, border or mirrorclamp");
}

VkFilter filter_from_name(const std::string& name) {
    if (name == "linear")  return VK_FILTER_LINEAR;
    if (name == "nearest") return VK_FILTER_NEAREST;
    throw std::runtime_error("unknown filter '" + name + "': use linear or nearest");
}

Texture load_texture(const Context& ctx, const std::string& path, const std::string& filter, bool mips) {
    TextureSampling sampling;
    sampling.filter = filter;
    return load_texture(ctx, path, sampling, mips);
}

Texture load_texture(const Context& ctx, const std::string& path, const TextureSampling& sampling, bool mips) {
    Texture tex;

    int w = 0, h = 0, channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &channels, 4);
    if (!pixels) {
        std::fprintf(stderr, "[shadertool] could not load texture: %s\n", path.c_str());
        return tex;
    }
    tex.width = static_cast<uint32_t>(w);
    tex.height = static_cast<uint32_t>(h);
    const VkDeviceSize byteCount = VkDeviceSize(w) * h * 4;

    uint32_t levels = 1;
    if (mips) {
        uint32_t d = tex.width > tex.height ? tex.width : tex.height;
        while (d > 1) { d >>= 1; ++levels; }
    }
    tex.mipLevels = levels;

    // Staging buffer holding the decoded pixels.
    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory stagingMem = VK_NULL_HANDLE;
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = byteCount;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        check(vkCreateBuffer(ctx.device, &bi, nullptr, &staging), "vkCreateBuffer(staging)");
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(ctx.device, staging, &req);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        check(vkAllocateMemory(ctx.device, &ai, nullptr, &stagingMem), "vkAllocateMemory(staging)");
        check(vkBindBufferMemory(ctx.device, staging, stagingMem, 0), "vkBindBufferMemory(staging)");
        void* mapped = nullptr;
        check(vkMapMemory(ctx.device, stagingMem, 0, byteCount, 0, &mapped), "vkMapMemory(staging)");
        std::memcpy(mapped, pixels, static_cast<size_t>(byteCount));
        vkUnmapMemory(ctx.device, stagingMem);
    }
    stbi_image_free(pixels);

    // The image itself. TRANSFER_SRC is needed as well as DST because mip
    // generation blits from each level into the next.
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {tex.width, tex.height, 1};
    ii.mipLevels = levels;
    ii.arrayLayers = 1;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
               VK_IMAGE_USAGE_SAMPLED_BIT;
    ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    check(vkCreateImage(ctx.device, &ii, nullptr, &tex.image), "vkCreateImage(texture)");
    {
        VkMemoryRequirements req{};
        vkGetImageMemoryRequirements(ctx.device, tex.image, &req);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
                                                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        check(vkAllocateMemory(ctx.device, &ai, nullptr, &tex.memory), "vkAllocateMemory(texture)");
        check(vkBindImageMemory(ctx.device, tex.image, tex.memory, 0), "vkBindImageMemory");
    }

    // One-shot command buffer: copy, then build the mip chain by blitting.
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.queueFamilyIndex = ctx.queue_family;
    VkCommandPool pool = VK_NULL_HANDLE;
    check(vkCreateCommandPool(ctx.device, &pci, nullptr, &pool), "vkCreateCommandPool(upload)");
    VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbi.commandPool = pool;
    cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbi.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    check(vkAllocateCommandBuffers(ctx.device, &cbi, &cmd), "vkAllocateCommandBuffers(upload)");
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer(upload)");

    transition_for_upload(cmd, tex.image, levels,
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        0, VK_ACCESS_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.imageExtent = {tex.width, tex.height, 1};
    vkCmdCopyBufferToImage(cmd, staging, tex.image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    int32_t mw = static_cast<int32_t>(tex.width);
    int32_t mh = static_cast<int32_t>(tex.height);
    for (uint32_t level = 1; level < levels; ++level) {
        // Previous level becomes the blit source.
        transition_for_upload(cmd, tex.image, levels,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
            level - 1, 1);

        VkImageBlit blit{};
        blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1};
        blit.srcOffsets[1] = {mw, mh, 1};
        blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1};
        blit.dstOffsets[1] = {mw > 1 ? mw / 2 : 1, mh > 1 ? mh / 2 : 1, 1};
        vkCmdBlitImage(cmd,
                       tex.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       tex.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                       1, &blit, VK_FILTER_LINEAR);

        transition_for_upload(cmd, tex.image, levels,
            VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_READ_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            level - 1, 1);

        if (mw > 1) mw /= 2;
        if (mh > 1) mh /= 2;
    }

    // The last level is still TRANSFER_DST.
    transition_for_upload(cmd, tex.image, levels,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        levels - 1, 1);

    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer(upload)");
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    check(vkQueueSubmit(ctx.queue, 1, &si, VK_NULL_HANDLE), "vkQueueSubmit(upload)");
    check(vkQueueWaitIdle(ctx.queue), "vkQueueWaitIdle(upload)");

    vkDestroyCommandPool(ctx.device, pool, nullptr);
    vkDestroyBuffer(ctx.device, staging, nullptr);
    vkFreeMemory(ctx.device, stagingMem, nullptr);

    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = tex.image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = VK_FORMAT_R8G8B8A8_UNORM;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, levels, 0, 1};
    check(vkCreateImageView(ctx.device, &vi, nullptr, &tex.view), "vkCreateImageView(texture)");

    const std::string& magName = sampling.mag.empty() ? sampling.filter : sampling.mag;
    const std::string& minName = sampling.min.empty() ? sampling.filter : sampling.min;
    const std::string& mipName = sampling.mip.empty() ? sampling.filter : sampling.mip;
    VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sci.magFilter = filter_from_name(magName);
    sci.minFilter = filter_from_name(minName);
    sci.mipmapMode = filter_from_name(mipName) == VK_FILTER_NEAREST ? VK_SAMPLER_MIPMAP_MODE_NEAREST
                                                                    : VK_SAMPLER_MIPMAP_MODE_LINEAR;
    sci.addressModeU = address_mode_from_name(sampling.addressU);
    sci.addressModeV = address_mode_from_name(sampling.addressV);
    if (sampling.anisotropy > 1.0f) {
        sci.anisotropyEnable = VK_TRUE;
        sci.maxAnisotropy = sampling.anisotropy;
    }
    sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;     // a 2D texture has no w
    sci.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;  // used only by border
    sci.maxLod = static_cast<float>(levels);
    check(vkCreateSampler(ctx.device, &sci, nullptr, &tex.sampler), "vkCreateSampler");

    tex.valid = true;
    return tex;
}

TextureBinding bind_texture(const Context& ctx, const Texture& tex) {
    TextureBinding binding;

    VkDescriptorSetLayoutBinding b{};
    b.binding = 0;
    b.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    b.descriptorCount = 1;
    b.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 1;
    li.pBindings = &b;
    check(vkCreateDescriptorSetLayout(ctx.device, &li, nullptr, &binding.layout),
          "vkCreateDescriptorSetLayout");

    VkDescriptorPoolSize size{};
    size.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    size.descriptorCount = 1;
    VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pi.maxSets = 1;
    pi.poolSizeCount = 1;
    pi.pPoolSizes = &size;
    check(vkCreateDescriptorPool(ctx.device, &pi, nullptr, &binding.pool),
          "vkCreateDescriptorPool");

    VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    ai.descriptorPool = binding.pool;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &binding.layout;
    check(vkAllocateDescriptorSets(ctx.device, &ai, &binding.set), "vkAllocateDescriptorSets");

    VkDescriptorImageInfo info{};
    info.sampler = tex.sampler;
    info.imageView = tex.view;
    info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.dstSet = binding.set;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &info;
    vkUpdateDescriptorSets(ctx.device, 1, &write, 0, nullptr);

    return binding;
}

// =============================================================================
// GLSL compilation via glslangValidator
// =============================================================================
static std::string run_command_capture(const std::string& cmd, int* exit_code) {
#ifdef _WIN32
    // _popen runs cmd.exe /c, which strips one outer pair of quotes: add a pair of our own,
    // so the quotes around each path survive.
    std::string full = "\"" + cmd + " 2>&1\"";
    FILE* pipe = _popen(full.c_str(), "r");
#else
    std::string full = cmd + " 2>&1";
    FILE* pipe = popen(full.c_str(), "r");
#endif
    if (!pipe) { if (exit_code) *exit_code = -1; return "failed to launch: " + cmd; }
    std::string out;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), pipe)) out += buf;
#ifdef _WIN32
    int rc = _pclose(pipe);                  // the exit code itself
#else
    int rc = pclose(pipe);                   // a wait status: 0 when the command succeeded
#endif
    if (exit_code) *exit_code = rc;
    return out;
}

static std::string quote(const std::string& s) { return "\"" + s + "\""; }

CompileResult compile_glsl(const std::string& source_path, const char* stage) {
    CompileResult res;

    if (!std::filesystem::exists(source_path)) {
        res.log = "file not found: " + source_path;
        return res;
    }

    const auto tmp = std::filesystem::temp_directory_path() /
                     ("shadertool_" + std::to_string(process_id()) + "_" + stage + ".spv");

    std::string cmd = "glslangValidator -V --target-env vulkan1.3 -S " +
                      std::string(stage) + " " + quote(source_path) +
                      " -o " + quote(tmp.string());
    int rc = 0;
    std::string log = run_command_capture(cmd, &rc);

    if (rc != 0 || !std::filesystem::exists(tmp)) {
        res.ok = false;
        res.log = log.empty() ? "glslangValidator failed (is it on PATH?)" : log;
        std::error_code ec; std::filesystem::remove(tmp, ec);
        return res;
    }

    std::ifstream in(tmp, std::ios::binary | std::ios::ate);
    if (!in) { res.log = "could not read compiled SPIR-V"; return res; }
    const std::streamsize size = in.tellg();
    in.seekg(0);
    res.spirv.resize(static_cast<size_t>(size) / sizeof(uint32_t));
    in.read(reinterpret_cast<char*>(res.spirv.data()), size);
    in.close();
    std::error_code ec; std::filesystem::remove(tmp, ec);

    res.ok = true;
    res.log = log;
    return res;
}

std::string validate_spirv(const std::vector<uint32_t>& spirv) {
    const auto tmp = std::filesystem::temp_directory_path() /
                     ("shadertool_val_" + std::to_string(process_id()) + ".spv");
    {
        std::ofstream out(tmp, std::ios::binary);
        if (!out) return "could not write temporary SPIR-V for validation";
        out.write(reinterpret_cast<const char*>(spirv.data()),
                  static_cast<std::streamsize>(spirv.size() * sizeof(uint32_t)));
    }
    int rc = 0;
    std::string log = run_command_capture("spirv-val " + quote(tmp.string()), &rc);
    std::error_code ec; std::filesystem::remove(tmp, ec);
    if (rc == 0) return {};
    return log.empty() ? "spirv-val reported a problem" : log;
}

// =============================================================================
// Built-in shader sources
// =============================================================================
const char* shared_glsl_header() {
    return R"GLSL(// shadertool.glsl — the uniform block every shadertool shader can use.
// Copy this block into your own shaders (or #include it if you compile with -I).
//
// layout(push_constant) uniform PC {
//     mat4  u_mvp;         // model-view-projection (mesh mode; identity in quad mode)
//     vec4  u_camera;      // xyz = camera world position
//     vec4  u_light;       // xyz = light world position
//     vec2  u_resolution;  // framebuffer size, pixels
//     vec2  u_mouse;       // cursor position, pixels, origin top-left
//     float u_time;        // seconds since start
//     int   u_frame;       // frame counter
// } pc;
)GLSL";
}

const char* default_quad_vert_viewports() {
    return R"GLSL(#version 450
#extension GL_ARB_shader_viewport_layer_array : require
// Fullscreen triangle, one instance per viewport.
layout(location = 0) out vec2 v_uv;

void main() {
    v_uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(v_uv * 2.0 - 1.0, 0.0, 1.0);
    gl_ViewportIndex = gl_InstanceIndex;
}
)GLSL";
}

const char* default_quad_vert() {
    return R"GLSL(#version 450
// Built-in fullscreen-triangle vertex shader (quad mode).
// Three vertices, no vertex buffer: positions come from gl_VertexIndex.
layout(location = 0) out vec2 v_uv;

void main() {
    // (0,0) (2,0) (0,2) in UV space -> a triangle that covers the whole screen.
    v_uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(v_uv * 2.0 - 1.0, 0.0, 1.0);
}
)GLSL";
}

const char* default_mesh_vert() {
    return R"GLSL(#version 450
// Built-in mesh vertex shader (sphere / cube / plane modes).
layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec3 v_normal;
layout(location = 2) out vec3 v_world;

layout(push_constant) uniform PC {
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main() {
    v_uv = in_uv;
    v_normal = in_normal;          // model == world for the built-in meshes
    v_world = in_pos;
    gl_Position = pc.u_mvp * vec4(in_pos, 1.0);
}
)GLSL";
}

const char* default_frag() {
    return R"GLSL(#version 450
// Built-in placeholder fragment shader. Replace this with your own.
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC {
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main() {
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    float pulse = 0.5 + 0.5 * sin(pc.u_time);
    out_color = vec4(uv.x, uv.y, pulse, 1.0);
}
)GLSL";
}



// ---------------------------------------------------------------------------
//  Cubemaps.
//
//  A cubemap is not six images. It is one image with six array layers and the
//  CUBE_COMPATIBLE creation flag, viewed with VK_IMAGE_VIEW_TYPE_CUBE. That is
//  why the copy below is a single command with six regions rather than six
//  uploads: the faces are layers of one allocation.
// ---------------------------------------------------------------------------
Texture load_cubemap(const Context& ctx, const std::vector<std::string>& paths,
                     bool linearFilter)
{
    Texture tex{};
    if (paths.size() != 6) {
        std::fprintf(stderr, "[shadertool] a cubemap needs exactly six faces, got %zu\n",
                     paths.size());
        return tex;
    }

    std::vector<stbi_uc*> faces(6, nullptr);
    int w = 0, h = 0, channels = 0;
    for (size_t i = 0; i < 6; ++i) {
        int fw = 0, fh = 0;
        faces[i] = stbi_load(paths[i].c_str(), &fw, &fh, &channels, STBI_rgb_alpha);
        if (faces[i] == nullptr) {
            std::fprintf(stderr, "[shadertool] could not load cube face: %s\n",
                         paths[i].c_str());
            for (auto* p : faces) { if (p != nullptr) stbi_image_free(p); }
            return tex;
        }
        if (i == 0) { w = fw; h = fh; }
        else if (fw != w || fh != h) {
            std::fprintf(stderr,
                "[shadertool] cube faces must all be the same size: %s is %dx%d, expected %dx%d\n",
                paths[i].c_str(), fw, fh, w, h);
            for (auto* p : faces) { if (p != nullptr) stbi_image_free(p); }
            return tex;
        }
    }
    if (w != h) {
        std::fprintf(stderr, "[shadertool] cube faces must be square, got %dx%d\n", w, h);
        for (auto* p : faces) stbi_image_free(p);
        return tex;
    }

    tex.width = static_cast<uint32_t>(w);
    tex.height = static_cast<uint32_t>(h);
    tex.mipLevels = 1;

    const VkDeviceSize faceBytes = static_cast<VkDeviceSize>(w) * h * 4;
    const VkDeviceSize totalBytes = faceBytes * 6;

    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory stagingMem = VK_NULL_HANDLE;
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = totalBytes;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        check(vkCreateBuffer(ctx.device, &bi, nullptr, &staging), "vkCreateBuffer(cube staging)");
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(ctx.device, staging, &req);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        check(vkAllocateMemory(ctx.device, &ai, nullptr, &stagingMem), "vkAllocateMemory(cube)");
        check(vkBindBufferMemory(ctx.device, staging, stagingMem, 0), "vkBindBufferMemory(cube)");
        void* mapped = nullptr;
        check(vkMapMemory(ctx.device, stagingMem, 0, totalBytes, 0, &mapped), "vkMapMemory(cube)");
        for (size_t i = 0; i < 6; ++i) {
            std::memcpy(static_cast<uint8_t*>(mapped) + i * faceBytes, faces[i],
                        static_cast<size_t>(faceBytes));
        }
        vkUnmapMemory(ctx.device, stagingMem);
    }
    for (auto* p : faces) stbi_image_free(p);

    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;   // without this the view fails
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {tex.width, tex.height, 1};
    ii.mipLevels = 1;
    ii.arrayLayers = 6;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    check(vkCreateImage(ctx.device, &ii, nullptr, &tex.image), "vkCreateImage(cube)");
    {
        VkMemoryRequirements req{};
        vkGetImageMemoryRequirements(ctx.device, tex.image, &req);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = ctx.find_memory_type(req.memoryTypeBits,
                                                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        check(vkAllocateMemory(ctx.device, &ai, nullptr, &tex.memory), "vkAllocateMemory(cube img)");
        check(vkBindImageMemory(ctx.device, tex.image, tex.memory, 0), "vkBindImageMemory(cube)");
    }

    VkCommandPool cubePool = VK_NULL_HANDLE;
    {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.queueFamilyIndex = ctx.queue_family;
        check(vkCreateCommandPool(ctx.device, &pci, nullptr, &cubePool),
              "vkCreateCommandPool(cube upload)");
        VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cbi.commandPool = cubePool;
        cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cbi.commandBufferCount = 1;
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        check(vkAllocateCommandBuffers(ctx.device, &cbi, &cmd),
              "vkAllocateCommandBuffers(cube)");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer(cube)");

        VkImageMemoryBarrier toDst{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        toDst.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        toDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        toDst.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toDst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toDst.image = tex.image;
        toDst.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6};
        toDst.srcAccessMask = 0;
        toDst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                             VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &toDst);

        std::vector<VkBufferImageCopy> regions(6);
        for (uint32_t i = 0; i < 6; ++i) {
            regions[i] = {};
            regions[i].bufferOffset = faceBytes * i;
            regions[i].imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, i, 1};
            regions[i].imageExtent = {tex.width, tex.height, 1};
        }
        vkCmdCopyBufferToImage(cmd, staging, tex.image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 6, regions.data());

        VkImageMemoryBarrier toRead = toDst;
        toRead.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        toRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        toRead.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        toRead.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr,
                             1, &toRead);
        check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer(cube)");
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        check(vkQueueSubmit(ctx.queue, 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit(cube)");
        check(vkQueueWaitIdle(ctx.queue), "vkQueueWaitIdle(cube)");
        vkDestroyCommandPool(ctx.device, cubePool, nullptr);
    }
    vkDestroyBuffer(ctx.device, staging, nullptr);
    vkFreeMemory(ctx.device, stagingMem, nullptr);

    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = tex.image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
    vi.format = VK_FORMAT_R8G8B8A8_UNORM;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6};
    check(vkCreateImageView(ctx.device, &vi, nullptr, &tex.view), "vkCreateImageView(cube)");

    VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    si.magFilter = linearFilter ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    si.minFilter = si.magFilter;
    si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    si.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    si.addressModeV = si.addressModeU;
    si.addressModeW = si.addressModeU;
    si.maxLod = 0.0f;
    check(vkCreateSampler(ctx.device, &si, nullptr, &tex.sampler), "vkCreateSampler(cube)");

    tex.valid = true;   // every object created; the caller now owns them
    return tex;
}

} // namespace st
