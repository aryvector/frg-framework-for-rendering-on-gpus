// Lesson 143's measuring program: glass.comp on the course's device. A glass cube, intersected analytically, in a uniform
// sky (left) and a split sky (right); every pixel against its exact expected value, found on the CPU by following both
// Fresnel branches at every surface.
#include <PathTracing/PathTracer.hpp>
#include <PathTracing/Random.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <array>
#include <vector>
using namespace FRG::PathTracing;
namespace {
using V = std::array<double, 3>;
V add(V a, V b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; } V mul(V a, double s) { return {a[0] * s, a[1] * s, a[2] * s}; }
double dot(V a, V b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; } V norm(V a) { return mul(a, 1.0 / std::sqrt(dot(a, a))); }
V cross(V a, V b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
double sgn(double v) { return v > 0 ? 1.0 : (v < 0 ? -1.0 : 0.0); }
double BoxHit(V o, V d, bool inside, V& n) {
    double tmin[3], tmax[3];
    for (int i = 0; i < 3; ++i) { const double a = (-0.5 - o[i]) / d[i], b = (0.5 - o[i]) / d[i]; tmin[i] = std::min(a, b); tmax[i] = std::max(a, b); }
    const double tn = std::max({tmin[0], tmin[1], tmin[2]}), tf = std::min({tmax[0], tmax[1], tmax[2]});
    if (inside) { const int ax = tf == tmax[0] ? 0 : tf == tmax[1] ? 1 : 2; n = {0, 0, 0}; n[ax] = sgn(d[ax]); return tf; }
    if (tn > tf || tf < 1e-6) return -1.0;
    const int ax = tn == tmin[0] ? 0 : tn == tmin[1] ? 1 : 2; n = {0, 0, 0}; n[ax] = -sgn(d[ax]); return tn;
}
double Fresnel(double cosi, double eta, double& cost) {
    const double sint2 = eta * eta * (1 - cosi * cosi);
    if (sint2 >= 1) { cost = 0; return 1.0; }
    cost = std::sqrt(1 - sint2);
    const double rs = (eta * cosi - cost) / (eta * cosi + cost), rp = (cosi - eta * cost) / (cosi + eta * cost);
    return 0.5 * (rs * rs + rp * rp);
}
double Sky(V d, bool split) { return split ? (d[1] > 0 ? 0.8 : 0.1) : 0.6; }
// The exact expected value, and the expected square (for the noise): both branches, weighted by their probabilities.
void Expect(V o, V d, bool inside, bool split, double w, int depth, double& m1, double& m2) {
    if (w < 1e-9 || depth >= 64) return;
    V n; const double t = BoxHit(o, d, inside, n);
    if (t < 0) { const double L = Sky(d, split); m1 += w * L; m2 += w * L * L; return; }
    const V p = add(o, mul(d, t)); const V facing = inside ? mul(n, -1) : n;
    const double cosi = -dot(d, facing), eta = inside ? 1.5 : 1.0 / 1.5; double cost;
    const double F = Fresnel(cosi, eta, cost);
    if (F > 0) Expect(add(p, mul(facing, 1e-4)), add(d, mul(facing, 2 * cosi)), inside, split, w * F, depth + 1, m1, m2);
    if (F < 1) Expect(add(p, mul(facing, -1e-4)), norm(add(mul(d, eta), mul(facing, eta * cosi - cost))), !inside, split, w * (1 - F), depth + 1, m1, m2);
}
} // namespace
static int g_err = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { ++g_err; std::printf("    validation: %s\n", d->pMessage); }
    return VK_FALSE;
}
int main(int argc, char** argv) {
    const char* out = argc > 1 ? argv[1] : "v114";
    const uint32_t W = 256, H = 128, kSamples = 256;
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
    std::ifstream sf("glass.comp.spv", std::ios::binary); std::vector<char> code((std::istreambuf_iterator<char>(sf)), {});
    VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smi.codeSize = code.size(); smi.pCode = (const uint32_t*)code.data(); VkShaderModule sm; vkCreateShaderModule(dev, &smi, nullptr, &sm);
    const VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, 8};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &sl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr; VkPipelineLayout pl; vkCreatePipelineLayout(dev, &pli, nullptr, &pl);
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
    const uint32_t pcv[2] = {64u, kSamples}; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 8, pcv);
    vkCmdDispatch(c, plan.groups.x, plan.groups.y, 1);
    b.oldLayout = VK_IMAGE_LAYOUT_GENERAL; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
    VkBufferImageCopy bc{}; bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {W, H, 1};
    vkCmdCopyImageToBuffer(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &bc); vkEndCommandBuffer(c);
    VkSubmitInfo su{VK_STRUCTURE_TYPE_SUBMIT_INFO}; su.commandBufferCount = 1; su.pCommandBuffers = &c; vkQueueSubmit(queue, 1, &su, VK_NULL_HANDLE); vkQueueWaitIdle(queue);
    std::vector<uint8_t> px(W * H * 4); { void* p; vkMapMemory(dev, rbMem, 0, px.size(), 0, &p); std::memcpy(px.data(), p, px.size()); vkUnmapMemory(dev, rbMem); }
    // Every pixel against its exact expected value. z = (GPU - exact) / the pixel's own noise over 256 paths.
    const V eye = {1.8, 0.45, 2.2}; const V fwd = norm(mul(eye, -1)); const V right = norm(cross(fwd, {0, 1, 0})); const V up = cross(right, fwd);
    std::vector<float> exact(W * H);
    double worstFurnace = 0, sumZ2 = 0; int bigZ = 0, count = 0;
    for (uint32_t y = 0; y < H; ++y) for (uint32_t x = 0; x < W; ++x) {
        const bool split = x >= W / 2;
        const double u = (((x % 128) + 0.5) / 128.0 * 2 - 1) * 0.45, v = (1 - (y + 0.5) / 128.0 * 2) * 0.45;
        double m1 = 0, m2 = 0; Expect(eye, norm(add(fwd, add(mul(right, u), mul(up, v)))), false, split, 1.0, 0, m1, m2);
        exact[y * W + x] = float(m1);
        const double gpu = px[(y * W + x) * 4] / 255.0;
        if (!split) worstFurnace = std::max(worstFurnace, std::fabs(gpu - 0.6));
        else { const double sd = std::sqrt(std::max(0.0, m2 - m1 * m1) / kSamples) + 0.5 / 255.0; const double z = (gpu - m1) / sd; sumZ2 += z * z; bigZ += std::fabs(z) > 4; ++count; }
    }
    std::printf("  furnace half: worst pixel differs from 0.6 by %.4f (one 8-bit step is 0.0039)\n", worstFurnace);
    std::printf("  split half: GPU against the exact expectation: rms z %.3f (about 1 if they agree), |z| > 4 in %d of %d pixels\n", std::sqrt(sumZ2 / count), bigZ, count);
    std::ofstream("exact114.f32", std::ios::binary).write((const char*)exact.data(), exact.size() * sizeof(float));
    std::ofstream(std::string(out) + ".raw", std::ios::binary).write((const char*)px.data(), px.size());
    std::printf("  validation errors: %d\n", g_err);
    return g_err ? 1 : 0;
}
