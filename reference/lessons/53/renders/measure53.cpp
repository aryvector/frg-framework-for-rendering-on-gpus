// Lesson 53's measurements, in plain Vulkan: what the GPU writes for values whose exact answer is known, and how far
// it is from that answer. measure53 TONEMAP.spv MEAN.spv: the subject's own shaders, compiled from the GLSL quoted
// in subject\ImageStatsSpirv.hpp. Built and run by make.py and halfmean.py (not in your copy: they read the
// maintainer's files).
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <random>
#include <vector>

namespace
{
VkDevice gDevice;
VkPhysicalDevice gPhysical;
VkQueue gQueue;
uint32_t gFamily = 0u;

std::vector<uint32_t> Load(const char* path)
{
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    std::vector<uint32_t> words(static_cast<size_t>(f.tellg()) / 4u);
    f.seekg(0);
    f.read(reinterpret_cast<char*>(words.data()), static_cast<std::streamsize>(words.size() * 4u));
    return words;
}

struct Buf { VkBuffer buffer; VkDeviceMemory memory; void* data; };
Buf MakeBuf(VkDeviceSize size)
{
    Buf b{};
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = size;
    bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    vkCreateBuffer(gDevice, &bi, nullptr, &b.buffer);
    VkMemoryRequirements need;
    vkGetBufferMemoryRequirements(gDevice, b.buffer, &need);
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gPhysical, &mp);
    uint32_t type = 0u;
    const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    while (!((need.memoryTypeBits >> type) & 1u) || (mp.memoryTypes[type].propertyFlags & want) != want) ++type;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = need.size;
    ai.memoryTypeIndex = type;
    vkAllocateMemory(gDevice, &ai, nullptr, &b.memory);
    vkBindBufferMemory(gDevice, b.buffer, b.memory, 0u);
    vkMapMemory(gDevice, b.memory, 0u, VK_WHOLE_SIZE, 0u, &b.data);
    return b;
}

// Runs @p spirv over @p in (floats) into @p outBytes, with push constants {exposure, count}, in @p groups groups.
std::vector<uint32_t> Run(const std::vector<uint32_t>& spirv, const std::vector<float>& in, size_t outWords, float exposure, uint32_t groups)
{
    Buf a = MakeBuf(in.size() * 4u), b = MakeBuf(outWords * 4u);
    std::memcpy(a.data, in.data(), in.size() * 4u);
    VkDescriptorSetLayoutBinding bind[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                            {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 2u;
    li.pBindings = bind;
    VkDescriptorSetLayout setLayout;
    vkCreateDescriptorSetLayout(gDevice, &li, nullptr, &setLayout);
    VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    pli.pushConstantRangeCount = 1u;
    pli.pPushConstantRanges = &range;
    VkPipelineLayout layout;
    vkCreatePipelineLayout(gDevice, &pli, nullptr, &layout);
    VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    mi.codeSize = spirv.size() * 4u;
    mi.pCode = spirv.data();
    VkShaderModule module;
    vkCreateShaderModule(gDevice, &mi, nullptr, &module);
    VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    ci.layout = layout;
    VkPipeline pipeline;
    vkCreateComputePipelines(gDevice, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 1u;
    dpi.pPoolSizes = &ps;
    VkDescriptorPool pool;
    vkCreateDescriptorPool(gDevice, &dpi, nullptr, &pool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = pool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set;
    vkAllocateDescriptorSets(gDevice, &dai, &set);
    VkDescriptorBufferInfo infos[2] = {{a.buffer, 0u, VK_WHOLE_SIZE}, {b.buffer, 0u, VK_WHOLE_SIZE}};
    VkWriteDescriptorSet w[2]{};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[k].dstSet = set;
        w[k].dstBinding = k;
        w[k].descriptorCount = 1u;
        w[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w[k].pBufferInfo = &infos[k];
    }
    vkUpdateDescriptorSets(gDevice, 2u, w, 0u, nullptr);
    VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    cpi.queueFamilyIndex = gFamily;
    VkCommandPool cpool;
    vkCreateCommandPool(gDevice, &cpi, nullptr, &cpool);
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = cpool;
    cai.commandBufferCount = 1u;
    VkCommandBuffer cb;
    vkAllocateCommandBuffers(gDevice, &cai, &cb);
    VkCommandBufferBeginInfo bgi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &bgi);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
    struct { float exposure; uint32_t count; } push{exposure, static_cast<uint32_t>(in.size())};
    vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, &push);
    vkCmdDispatch(cb, groups, 1u, 1u);
    VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
    vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cb;
    vkQueueSubmit(gQueue, 1u, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(gQueue);
    std::vector<uint32_t> out(outWords);
    std::memcpy(out.data(), b.data, outWords * 4u);
    vkDestroyCommandPool(gDevice, cpool, nullptr);
    vkDestroyDescriptorPool(gDevice, pool, nullptr);
    vkDestroyPipeline(gDevice, pipeline, nullptr);
    vkDestroyShaderModule(gDevice, module, nullptr);
    vkDestroyPipelineLayout(gDevice, layout, nullptr);
    vkDestroyDescriptorSetLayout(gDevice, setLayout, nullptr);
    for (Buf* x : {&a, &b})
    {
        vkDestroyBuffer(gDevice, x->buffer, nullptr);
        vkFreeMemory(gDevice, x->memory, nullptr);
    }
    return out;
}
} // namespace

int main(int argc, char** argv)
{
    if (argc < 3) return 2;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance;
    vkCreateInstance(&ici, nullptr, &instance);
    uint32_t n = 1u;
    vkEnumeratePhysicalDevices(instance, &n, &gPhysical);
    float priority = 1.0f;
    VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    q.queueFamilyIndex = gFamily;
    q.queueCount = 1u;
    q.pQueuePriorities = &priority;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1u;
    dci.pQueueCreateInfos = &q;
    vkCreateDevice(gPhysical, &dci, nullptr, &gDevice);
    vkGetDeviceQueue(gDevice, gFamily, 0u, &gQueue);
    const std::vector<uint32_t> tonemap = Load(argv[1]), sum = Load(argv[2]);

    // 1. Tonemap: 65536 random values from 0 to 8, exposure 1.5, against the same sums done exactly (in double).
    std::mt19937 rng(53u);
    std::vector<float> v(65536u);
    for (float& x : v) x = float(rng() >> 8u) * 0x1p-24f * 8.0f;   // as the tests make them: 24 random bits, exactly a float
    const float exposure = 1.5f;
    const std::vector<uint32_t> got = Run(tonemap, v, v.size(), exposure, uint32_t(v.size() / 64u));
    uint32_t nearest = 0u, other = 0u, ties = 0u, closeToHalf = 0u;
    double worst = 0.0, worstClose = 1.0;
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double x = double(v[i]) * double(exposure);
        const double r = x / (1.0 + x) * 255.0;              // the exact code, before rounding
        const double frac = r - std::floor(r);
        worstClose = std::min(worstClose, std::abs(frac - 0.5));
        if (std::abs(frac - 0.5) < 1e-4) ++closeToHalf;
        const double dev = std::abs(double(got[i]) - r);
        worst = std::max(worst, dev);
        if (dev < 0.5) ++nearest;
        else if (dev == 0.5) ++ties;
        else ++other;
    }
    std::printf("tonemap, 65536 random values from 0 to 8, exposure 1.5:\n");
    std::printf("  the nearest code: %u; a tie: %u; another code: %u\n", nearest, ties, other);
    std::printf("  the largest distance from the exact code: %.6f\n", worst);
    std::printf("  values whose exact code is within 0.0001 of a half: %u; the closest: %.2e\n", closeToHalf, worstClose);
    // The edges: 0, a value whose code is exactly 127.5 or near it, and the largest.
    std::printf("the ends, and two values between, exposure 1:\n");
    for (float x : {0.0f, 1e-30f, 1.0f, 100.0f, 1e30f})
    {
        const std::vector<uint32_t> one = Run(tonemap, std::vector<float>(64u, x), 64u, 1.0f, 1u);
        std::printf("  %g: code %u\n", double(x), one[0]);
    }

    // 2. The mean: one invocation adds the values in order.
    for (uint32_t count : {256u, 4096u, 65536u})
    {
        std::vector<float> w(v.begin(), v.begin() + count);
        const std::vector<uint32_t> m = Run(sum, w, 1u, 1.0f, 1u);
        float gpu;
        std::memcpy(&gpu, &m[0], 4u);
        double exact = 0.0, absSum = 0.0;
        for (float x : w) { exact += double(x); absSum += std::abs(double(x)); }
        const double sum = exact;   // exact: each value is k x 2^-21 with k < 2^24, so 65536 of them need at most 40 bits
        exact /= count;
        const double u = std::ldexp(1.0, -24);
        // The sum, then the division. No RoundingModeRTE: each add may go either way, off by under 1 ULP, at most 2u.
        const double bound = (count - 1u) * 2.0 * u * absSum / count / std::abs(exact) + 2.5 * 2.0 * u;
        std::printf("mean of %5u values, sum %.3f: relative error %.2e, the bound %.2e, 1 / count %.2e\n", count, sum,
                    std::abs(double(gpu) - exact) / exact, bound, 1.0 / count);
    }
    vkDestroyDevice(gDevice, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
