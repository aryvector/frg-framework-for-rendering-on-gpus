// Lesson 145's measuring program: reservoir.comp on the course's device. Four bands of reservoirs, and every pixel predicted
// on the CPU with the engine's UpdateReservoir, FinalizeReservoir and CombineReservoirs.
#include <PathTracing/PathTracer.hpp>
#include <PathTracing/Reservoir.hpp>
#include <PathTracing/Random.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
using namespace FRG::PathTracing;
static int g_err = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { ++g_err; std::printf("    validation: %s\n", d->pMessage); }
    return VK_FALSE;
}
int main(int argc, char** argv) {
    const char* out = argc > 1 ? argv[1] : "v116";
    const uint32_t W = 256, H = 128;
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; mci.pfnUserCallback = cb;
    const char* layers[] = {"VK_LAYER_KHRONOS_validation"}; const char* ex[] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mci}; ici.pApplicationInfo = &ai;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = layers; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = ex;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) return 1;
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    float pr = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &pr;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice dev; if (vkCreateDevice(pd, &dci, nullptr, &dev)) return 1;
    VkQueue queue; vkGetDeviceQueue(dev, 0, 0, &queue);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    auto memType = [&](uint32_t bits, VkMemoryPropertyFlags want) { for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i; return 0u; };
    VkImage img; VkDeviceMemory imgMem; VkImageView view;
    { VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM; ii.extent = {W, H, 1};
      ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
      vkCreateImage(dev, &ii, nullptr, &img); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, img, &r);
      VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = r.size; mai.memoryTypeIndex = memType(r.memoryTypeBits, 0);
      vkAllocateMemory(dev, &mai, nullptr, &imgMem); vkBindImageMemory(dev, img, imgMem, 0);
      VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = ii.format; vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      vkCreateImageView(dev, &vi, nullptr, &view); }
    VkBuffer rb; VkDeviceMemory rbMem;
    { VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = W * H * 4; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; vkCreateBuffer(dev, &bi, nullptr, &rb);
      VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, rb, &r); VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = r.size;
      mai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); vkAllocateMemory(dev, &mai, nullptr, &rbMem); vkBindBufferMemory(dev, rb, rbMem, 0); }
    VkDescriptorSetLayoutBinding lb{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 1; dl.pBindings = &lb; VkDescriptorSetLayout sl; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &sl);
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}; VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = 1; dp.poolSizeCount = 1; dp.pPoolSizes = &ps;
    VkDescriptorPool pool; vkCreateDescriptorPool(dev, &dp, nullptr, &pool);
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; sa.descriptorPool = pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &sl; VkDescriptorSet set; vkAllocateDescriptorSets(dev, &sa, &set);
    VkDescriptorImageInfo di{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSet wd{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; wd.dstSet = set; wd.dstBinding = 0; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; wd.pImageInfo = &di;
    vkUpdateDescriptorSets(dev, 1, &wd, 0, nullptr);
    std::ifstream sf("reservoir.comp.spv", std::ios::binary); std::vector<char> code((std::istreambuf_iterator<char>(sf)), {});
    VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smi.codeSize = code.size(); smi.pCode = (const uint32_t*)code.data(); VkShaderModule sm; vkCreateShaderModule(dev, &smi, nullptr, &sm);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &sl; VkPipelineLayout pl; vkCreatePipelineLayout(dev, &pli, nullptr, &pl);
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", nullptr};
    cpi.layout = pl; VkPipeline pipe; vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpi, nullptr, &pipe);
    VkCommandPoolCreateInfo cpc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; vkCreateCommandPool(dev, &cpc, nullptr, &cp);
    VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool = cp; ca.commandBufferCount = 1; VkCommandBuffer c; vkAllocateCommandBuffers(dev, &ca, &c);
    VkCommandBufferBeginInfo bg{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(c, &bg);
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}; b.image = img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_GENERAL; b.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
    vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipe); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &set, 0, nullptr);
    const PathTracerPlan plan = PlanPathTracer({W, H}, 1u, 0u, {8u, 8u, 1u});
    vkCmdDispatch(c, plan.groups.x, plan.groups.y, 1);
    b.oldLayout = VK_IMAGE_LAYOUT_GENERAL; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
    VkBufferImageCopy bc{}; bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {W, H, 1};
    vkCmdCopyImageToBuffer(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &bc); vkEndCommandBuffer(c);
    VkSubmitInfo su{VK_STRUCTURE_TYPE_SUBMIT_INFO}; su.commandBufferCount = 1; su.pCommandBuffers = &c; vkQueueSubmit(queue, 1, &su, VK_NULL_HANDLE); vkQueueWaitIdle(queue);
    std::vector<uint8_t> px(W * H * 4); { void* p; vkMapMemory(dev, rbMem, 0, px.size(), 0, &p); std::memcpy(px.data(), p, px.size()); vkUnmapMemory(dev, rbMem); }
    // Every pixel against the CPU, with the engine's reservoir; then each band's mean and spread.
    int mismatched = 0, worst = 0;
    const char* names[4] = {"A one of four, 1:2:3:4 ", "B RIS, 8 candidates    ", "C one plain sample     ", "D 4 + 4, combined      "};
    double sum[4] = {}, sq[4] = {};
    std::vector<float> xs;
    auto ris = [&](Rng& rng, uint32_t m) { Reservoir r;
        for (uint32_t i = 0; i < m; ++i) { const float x = NextFloat(rng); xs.push_back(x); UpdateReservoir(r, uint32_t(xs.size() - 1), x, x, NextFloat(rng)); }
        FinalizeReservoir(r); return r; };
    auto estimate = [&](const Reservoir& r) { const float y = xs[r.sample]; return r.contributionWeight > 0.0f ? y * y * r.contributionWeight : 0.0f; };
    for (uint32_t y = 0; y < H; ++y) for (uint32_t x = 0; x < W; ++x) {
        const uint32_t band = x / 64u; Rng rng = PixelRng(x, y, W, 0u); float v; xs.clear();
        if (band == 0u) { Reservoir r; for (uint32_t k = 0; k < 4u; ++k) UpdateReservoir(r, k, float(k + 1), 1.0f, NextFloat(rng)); v = (float(r.sample) + 0.5f) / 4.0f; }
        else if (band == 1u) v = estimate(ris(rng, 8u));
        else if (band == 2u) { const float a = NextFloat(rng); v = a * a; }
        else { const Reservoir a = ris(rng, 4u), b = ris(rng, 4u); Reservoir c;
               CombineReservoirs(c, a, a.targetPdf, NextFloat(rng)); CombineReservoirs(c, b, b.targetPdf, NextFloat(rng)); FinalizeReservoir(c); v = estimate(c); }
        const long cpu = std::lround(std::min(1.0f, std::max(0.0f, v)) * 255.0f); const int d = int(std::labs(cpu - long(px[(y * W + x) * 4])));
        mismatched += d > 1; worst = std::max(worst, d);
        const double g = px[(y * W + x) * 4] / 255.0; sum[band] += g; sq[band] += g * g;
    }
    std::printf("  pixels more than 1 step from the CPU's prediction: %d of %u (worst %d)\n", mismatched, W * H, worst);
    for (int b = 0; b < 4; ++b) { const double n = 64.0 * H, m = sum[b] / n;
        std::printf("  %s mean %.4f, spread %.4f\n", names[b], m, std::sqrt(std::max(0.0, sq[b] / n - m * m))); }
    std::ofstream(std::string(out) + ".raw", std::ios::binary).write((const char*)px.data(), px.size());
    std::printf("  validation errors: %d\n", g_err);
    return g_err ? 1 : 0;
}
