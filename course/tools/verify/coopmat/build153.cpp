// Lesson 153's checker: portable.comp and coopmat.comp on whatever GPU this runs on. Standalone, needing only the Vulkan SDK
// (VerifyCoopMat.bat builds it). It computes C = A x B three ways: on the
// CPU in double from the same fp16 values, with the portable shader, and with cooperative matrices if the device supports them
// at M = N = K = 16, fp16 A and B, fp32 C, subgroup scope; and compares all three. Columns 4 to 15 of B each pick exactly one
// value of A, so a wrong matrix layout shows there as wrong values, not just small errors.
//   usage: build153 [out-name]      writes <out-name>.raw (the image, 256 x 128 RGBA) and prints a report; exit code 0 if all passed
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {
constexpr uint32_t kRows = 8192, kW = 64, kH = 128;

// fp32 -> fp16, round to nearest even; fp16 -> fp32. Normal and subnormal values; the inputs here are all within [-1, 1].
uint16_t ToHalf(float f) {
    uint32_t x; std::memcpy(&x, &f, 4);
    const uint32_t sign = (x >> 16) & 0x8000u; int32_t exp = int32_t((x >> 23) & 0xFFu) - 127 + 15; uint32_t man = x & 0x7FFFFFu;
    if (exp <= 0) {                                              // subnormal half, or zero
        if (exp < -10) return uint16_t(sign);
        man |= 0x800000u; const uint32_t shift = uint32_t(14 - exp);
        uint32_t h = man >> shift; const uint32_t rem = man & ((1u << shift) - 1u), half = 1u << (shift - 1u);
        if (rem > half || (rem == half && (h & 1u))) ++h;
        return uint16_t(sign | h);
    }
    uint32_t h = (uint32_t(exp) << 10) | (man >> 13); const uint32_t rem = man & 0x1FFFu;
    if (rem > 0x1000u || (rem == 0x1000u && (h & 1u))) ++h;       // may carry into the exponent: still correct
    return uint16_t(sign | h);
}
float FromHalf(uint16_t h) {
    const uint32_t sign = uint32_t(h & 0x8000u) << 16; uint32_t exp = (h >> 10) & 0x1Fu, man = h & 0x3FFu, x;
    if (exp == 0) { if (man == 0) x = sign; else { exp = 1; while (!(man & 0x400u)) { man <<= 1; --exp; } man &= 0x3FFu; x = sign | ((exp + 112u) << 23) | (man << 13); } }
    else x = sign | ((exp + 112u) << 23) | (man << 13);
    float f; std::memcpy(&f, &x, 4); return f;
}

// The input image: an 8-pixel checkerboard, 0.25 and 0.75, plus a gentle ramp across x.
float Input(int x, int y) {
    x = std::clamp(x, 0, int(kW) - 1); y = std::clamp(y, 0, int(kH) - 1);
    return (((x >> 3) + (y >> 3)) & 1 ? 0.75f : 0.25f) + 0.2f * float(x) / 63.0f - 0.1f;
}

std::vector<uint32_t> ReadSpirv(const char* path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate); if (!f) return {};
    const size_t n = size_t(f.tellg()); std::vector<uint32_t> w(n / 4); f.seekg(0); f.read(reinterpret_cast<char*>(w.data()), std::streamsize(n)); return w;
}
#define CHECK_VK(x) do { const VkResult r_ = (x); if (r_ != VK_SUCCESS) { std::printf("  %s failed: %d\n", #x, int(r_)); return 2; } } while (0)
} // namespace

int main(int argc, char** argv) {
    const std::string out = argc > 1 ? argv[1] : "v153";
    // ---- A, B and the CPU's C ----
    std::vector<uint16_t> A(kRows * 16), B(16 * 16, 0);
    for (uint32_t y = 0; y < kH; ++y) for (uint32_t x = 0; x < kW; ++x)
        for (int k = 0; k < 16; ++k) A[(y * kW + x) * 16 + k] = ToHalf(Input(int(x) + k % 4 - 1, int(y) + k / 4 - 1));   // offsets -1..2
    for (int k = 0; k < 16; ++k) {
        const int dx = k % 4, dy = k / 4; const bool inner = (dx == 1 || dx == 2) && (dy == 1 || dy == 2);
        B[k * 16 + 0] = ToHalf(1.0f / 16.0f);                                  // box blur
        B[k * 16 + 1] = ToHalf(dx < 2 ? -0.125f : 0.125f);                     // horizontal gradient
        B[k * 16 + 2] = ToHalf(dy < 2 ? -0.125f : 0.125f);                     // vertical gradient
        B[k * 16 + 3] = ToHalf(inner ? 0.5f : -1.0f / 12.0f);                  // sharpen
        if (k < 12) B[k * 16 + 4 + k] = ToHalf(1.0f);                          // columns 4..15 pick A's value k: the layout test
    }
    std::vector<double> cpu(kRows * 16);
    for (uint32_t r = 0; r < kRows; ++r) for (int c = 0; c < 16; ++c) {
        double s = 0; for (int k = 0; k < 16; ++k) s += double(FromHalf(A[r * 16 + k])) * double(FromHalf(B[k * 16 + c])); cpu[r * 16 + c] = s; }

    // ---- Vulkan: an instance, and a device that can run 16-bit storage, preferring one with cooperative matrices ----
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &ai;
    // The validation layer, if it is installed: every error it reports is counted, and the first few printed. The cooperative path
    // cannot be run where this was written, so on your machine the layer is the second pair of eyes.
    uint32_t nl = 0; vkEnumerateInstanceLayerProperties(&nl, nullptr); std::vector<VkLayerProperties> layers(nl); vkEnumerateInstanceLayerProperties(&nl, layers.data());
    bool validation = false; for (auto& l : layers) { if (!std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation")) validation = true; }
    const char* layerName = "VK_LAYER_KHRONOS_validation"; const char* instExt = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    static int validationErrors = 0;
    VkDebugUtilsMessengerCreateInfoEXT dmi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    dmi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    dmi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    dmi.pfnUserCallback = [](VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) -> VkBool32 {
        if (++validationErrors <= 3) std::printf("  VALIDATION: %s\n", d->pMessage);
        return VK_FALSE; };
    if (validation) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layerName; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &instExt; ici.pNext = &dmi; }
    VkInstance inst; CHECK_VK(vkCreateInstance(&ici, nullptr, &inst));
    // The pNext messenger above covers only vkCreateInstance and vkDestroyInstance; every other call needs a real one.
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    if (validation) { const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"));
                      if (create) create(inst, &dmi, nullptr, &messenger); }
    std::printf("  validation layer: %s\n", validation && messenger ? "on" : "not installed: errors in the API calls would go unreported");
    const auto getProps = reinterpret_cast<PFN_vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR>(vkGetInstanceProcAddr(inst, "vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR"));
    uint32_t nd = 0; vkEnumeratePhysicalDevices(inst, &nd, nullptr); std::vector<VkPhysicalDevice> devs(nd); vkEnumeratePhysicalDevices(inst, &nd, devs.data());
    if (nd == 0) { std::printf("  no Vulkan device\n"); return 2; }
    auto hasExt = [](VkPhysicalDevice d, const char* name) { uint32_t n = 0; vkEnumerateDeviceExtensionProperties(d, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> e(n); vkEnumerateDeviceExtensionProperties(d, nullptr, &n, e.data());
        for (auto& x : e) { if (!std::strcmp(x.extensionName, name)) return true; }
        return false; };
    auto shapeOk = [&](VkPhysicalDevice d) {
        if (!getProps || !hasExt(d, VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME)) return false;
        uint32_t n = 0; getProps(d, &n, nullptr); std::vector<VkCooperativeMatrixPropertiesKHR> p(n, {VK_STRUCTURE_TYPE_COOPERATIVE_MATRIX_PROPERTIES_KHR}); getProps(d, &n, p.data());
        for (auto& q : p) if (q.MSize == 16 && q.NSize == 16 && q.KSize == 16 && q.AType == VK_COMPONENT_TYPE_FLOAT16_KHR && q.BType == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                               q.CType == VK_COMPONENT_TYPE_FLOAT32_KHR && q.ResultType == VK_COMPONENT_TYPE_FLOAT32_KHR && q.scope == VK_SCOPE_SUBGROUP_KHR) return true;
        return false; };
    VkPhysicalDevice pd = devs[0]; for (auto d : devs) if (shapeOk(d)) { pd = d; break; }
    VkPhysicalDeviceProperties props; vkGetPhysicalDeviceProperties(pd, &props);
    // What the device offers
    VkPhysicalDeviceCooperativeMatrixFeaturesKHR cmF{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR};
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceVulkan11Features f11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
    const bool cmExt = hasExt(pd, VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME);
    f11.pNext = &f12; f12.pNext = &f13; f13.pNext = cmExt ? &cmF : nullptr;
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2}; f2.pNext = &f11; vkGetPhysicalDeviceFeatures2(pd, &f2);
    VkPhysicalDeviceVulkan11Properties p11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES};
    VkPhysicalDeviceProperties2 pp2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2}; pp2.pNext = &p11; vkGetPhysicalDeviceProperties2(pd, &pp2);
    std::printf("  device: %s (Vulkan %u.%u), subgroup size %u\n", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), p11.subgroupSize);
    if (!f11.storageBuffer16BitAccess) { std::printf("  this device has no 16-bit storage: neither path can run\n"); return 2; }
    // maintenance4 too: the workgroup size is a specialization constant, which compiles to LocalSizeId: found on an AMD RX 9070 XT,
    // the first GPU to run this path; lavapipe, having no cooperative matrices, never created the shader module to object.
    // The stages that may use cooperative matrices must include compute: VUID-RuntimeSpirv-cooperativeMatrixSupportedStages-08985.
    VkPhysicalDeviceCooperativeMatrixPropertiesKHR cmP{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_PROPERTIES_KHR};
    if (cmExt) { VkPhysicalDeviceProperties2 cp2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2}; cp2.pNext = &cmP; vkGetPhysicalDeviceProperties2(pd, &cp2); }
    const bool computeStage = (cmP.cooperativeMatrixSupportedStages & VK_SHADER_STAGE_COMPUTE_BIT) != 0;
    const bool coop = cmExt && cmF.cooperativeMatrix && f12.shaderFloat16 && f12.vulkanMemoryModel && f13.maintenance4 && shapeOk(pd) && computeStage;
    std::printf("  cooperative matrices, 16 x 16 x 16, fp16 x fp16 -> fp32, subgroup scope: %s\n",
                coop ? "supported" : !cmExt ? "not available (no VK_KHR_cooperative_matrix)" : !shapeOk(pd) ? "not available (this shape is not listed)"
                     : !computeStage ? "not available (not offered to compute shaders)"
                     : !f13.maintenance4 ? "not available (no maintenance4, which LocalSizeId needs)" : "not available (a required feature is missing)");
    // Enable exactly what is needed
    VkPhysicalDeviceCooperativeMatrixFeaturesKHR cmE{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR}; cmE.cooperativeMatrix = coop;
    VkPhysicalDeviceVulkan13Features e13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; e13.computeFullSubgroups = f13.computeFullSubgroups; e13.maintenance4 = coop; e13.pNext = coop ? &cmE : nullptr;
    VkPhysicalDeviceVulkan12Features e12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES}; e12.shaderFloat16 = coop; e12.vulkanMemoryModel = coop; e12.pNext = &e13;
    VkPhysicalDeviceVulkan11Features e11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES}; e11.storageBuffer16BitAccess = VK_TRUE; e11.pNext = &e12;
    uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, nullptr); std::vector<VkQueueFamilyProperties> qf(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qf.data());
    uint32_t family = 0; while (family < nq && !(qf[family].queueFlags & VK_QUEUE_COMPUTE_BIT)) ++family;
    const float prio = 1.0f; VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qci.queueFamilyIndex = family; qci.queueCount = 1; qci.pQueuePriorities = &prio;
    const char* ext[] = {VK_KHR_COOPERATIVE_MATRIX_EXTENSION_NAME};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.pNext = &e11; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = coop ? 1u : 0u; dci.ppEnabledExtensionNames = ext;
    VkDevice dev; CHECK_VK(vkCreateDevice(pd, &dci, nullptr, &dev)); VkQueue queue; vkGetDeviceQueue(dev, family, 0, &queue);

    // ---- Buffers: host-visible and coherent: simple, and fast enough for 800 KB ----
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    struct Buf { VkBuffer b; VkDeviceMemory m; VkDeviceSize size; };
    auto makeBuf = [&](VkDeviceSize size, const void* data, Buf& o) -> VkResult {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = size; bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        VkResult r = vkCreateBuffer(dev, &bi, nullptr, &o.b); if (r) return r; o.size = size;
        VkMemoryRequirements req; vkGetBufferMemoryRequirements(dev, o.b, &req);
        uint32_t t = 0; const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        while (t < mp.memoryTypeCount && !((req.memoryTypeBits >> t & 1u) && (mp.memoryTypes[t].propertyFlags & want) == want)) ++t;
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = req.size; mai.memoryTypeIndex = t;
        r = vkAllocateMemory(dev, &mai, nullptr, &o.m); if (r) return r; vkBindBufferMemory(dev, o.b, o.m, 0);
        void* p; vkMapMemory(dev, o.m, 0, size, 0, &p); if (data) std::memcpy(p, data, size_t(size)); else std::memset(p, 0, size_t(size)); vkUnmapMemory(dev, o.m);
        return VK_SUCCESS; };
    Buf bA, bB, bC; CHECK_VK(makeBuf(A.size() * 2, A.data(), bA)); CHECK_VK(makeBuf(B.size() * 2, B.data(), bB)); CHECK_VK(makeBuf(kRows * 16 * 4, nullptr, bC));
    VkDescriptorSetLayoutBinding lb[3]; for (uint32_t i = 0; i < 3; ++i) lb[i] = {i, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 3; dl.pBindings = lb;
    VkDescriptorSetLayout sl; CHECK_VK(vkCreateDescriptorSetLayout(dev, &dl, nullptr, &sl));
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &sl;
    VkPipelineLayout pl; CHECK_VK(vkCreatePipelineLayout(dev, &pli, nullptr, &pl));
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3}; VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = 1; dp.poolSizeCount = 1; dp.pPoolSizes = &ps;
    VkDescriptorPool pool; CHECK_VK(vkCreateDescriptorPool(dev, &dp, nullptr, &pool));
    VkDescriptorSetAllocateInfo da{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; da.descriptorPool = pool; da.descriptorSetCount = 1; da.pSetLayouts = &sl;
    VkDescriptorSet set; CHECK_VK(vkAllocateDescriptorSets(dev, &da, &set));
    VkDescriptorBufferInfo bis[3] = {{bA.b, 0, bA.size}, {bB.b, 0, bB.size}, {bC.b, 0, bC.size}}; VkWriteDescriptorSet w[3];
    for (uint32_t i = 0; i < 3; ++i) { w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; w[i].dstSet = set; w[i].dstBinding = i; w[i].descriptorCount = 1; w[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[i].pBufferInfo = &bis[i]; }
    vkUpdateDescriptorSets(dev, 3, w, 0, nullptr);
    VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; cpi.queueFamilyIndex = family; VkCommandPool cp; CHECK_VK(vkCreateCommandPool(dev, &cpi, nullptr, &cp));

    // One path: build its pipeline, dispatch, wait, read C back.
    auto run = [&](const char* spv, bool coopPath, std::vector<float>& C) -> int {
        const std::vector<uint32_t> code = ReadSpirv(spv); if (code.empty()) { std::printf("  cannot read %s\n", spv); return 2; }
        VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smi.codeSize = code.size() * 4; smi.pCode = code.data();
        VkShaderModule sm; CHECK_VK(vkCreateShaderModule(dev, &smi, nullptr, &sm));
        const uint32_t sgSize = p11.subgroupSize; const VkSpecializationMapEntry me{0, 0, 4}; const VkSpecializationInfo si{1, &me, 4, &sgSize};
        VkComputePipelineCreateInfo cpci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}; cpci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; cpci.stage.module = sm; cpci.stage.pName = "main";
        if (coopPath) { cpci.stage.pSpecializationInfo = &si; if (f13.computeFullSubgroups) cpci.stage.flags = VK_PIPELINE_SHADER_STAGE_CREATE_REQUIRE_FULL_SUBGROUPS_BIT; }
        cpci.layout = pl; VkPipeline pipe; CHECK_VK(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpci, nullptr, &pipe));
        VkCommandBufferAllocateInfo cba{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cba.commandPool = cp; cba.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cba.commandBufferCount = 1;
        VkCommandBuffer cb; CHECK_VK(vkAllocateCommandBuffers(dev, &cba, &cb));
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(cb, &bi);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &set, 0, nullptr);
        if (coopPath) vkCmdDispatch(cb, kRows / 16, 1, 1);          // one subgroup per 16-row tile
        else vkCmdDispatch(cb, 1, kRows / 4, 1);                     // 16 x 4 invocations a group
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER}; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        vkEndCommandBuffer(cb);
        VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO}; sub.commandBufferCount = 1; sub.pCommandBuffers = &cb;
        CHECK_VK(vkQueueSubmit(queue, 1, &sub, VK_NULL_HANDLE)); CHECK_VK(vkQueueWaitIdle(queue));
        C.resize(kRows * 16); void* p; vkMapMemory(dev, bC.m, 0, bC.size, 0, &p); std::memcpy(C.data(), p, size_t(bC.size)); std::memset(p, 0, size_t(bC.size)); vkUnmapMemory(dev, bC.m);
        vkDestroyPipeline(dev, pipe, nullptr); vkDestroyShaderModule(dev, sm, nullptr); vkFreeCommandBuffers(dev, cp, 1, &cb);
        return 0; };
    // Compare one GPU result with the CPU's: the largest difference, and the layout columns, which must be exact.
    auto report = [&](const char* name, const std::vector<float>& C) {
        double worst = 0; uint32_t layoutWrong = 0;
        for (uint32_t r = 0; r < kRows; ++r) for (int c = 0; c < 16; ++c) {
            worst = std::max(worst, std::fabs(double(C[r * 16 + c]) - cpu[r * 16 + c]));
            if (c >= 4 && C[r * 16 + c] != FromHalf(A[r * 16 + (c - 4)])) ++layoutWrong; }
        const bool ok = worst <= 1e-5 && layoutWrong == 0;
        std::printf("  %s: largest difference from the CPU %.2e; layout columns wrong in %u of %u values: %s\n", name, worst, layoutWrong, kRows * 12, ok ? "PASS" : "FAIL");
        return ok; };

    std::vector<float> Cp, Cc; bool pass = true;
    if (int r = run("portable.spv", false, Cp)) return r;
    pass &= report("portable path   ", Cp);
    bool coopRan = false;
    if (coop) { if (int r = run("coopmat.spv", true, Cc)) return r; coopRan = true; pass &= report("cooperative path", Cc);
        double d = 0; for (size_t i = 0; i < Cp.size(); ++i) d = std::max(d, double(std::fabs(Cp[i] - Cc[i])));
        std::printf("  cooperative against portable: largest difference %.2e\n", d); }
    // The image, from the cooperative result if it ran: blur, 0.5 + x gradient, 0.5 + y gradient, sharpen, 64 columns each.
    const std::vector<float>& C = coopRan ? Cc : Cp;
    std::vector<uint8_t> px(256 * 128 * 4, 255);
    for (uint32_t y = 0; y < kH; ++y) for (uint32_t x = 0; x < 256; ++x) {
        const uint32_t band = x / 64, row = y * kW + x % 64; const float v = C[row * 16 + band] + (band == 1 || band == 2 ? 0.5f : 0.0f);
        const uint8_t g = uint8_t(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f)); for (int ch = 0; ch < 3; ++ch) px[(y * 256 + x) * 4 + ch] = g; }
    std::ofstream(out + ".raw", std::ios::binary).write(reinterpret_cast<const char*>(px.data()), std::streamsize(px.size()));
    std::printf("  image from the %s path: %s.raw\n", coopRan ? "cooperative" : "portable", out.c_str());
    // Everything the device made, destroyed before the device; then the error count, so errors at teardown count too.
    vkDestroyCommandPool(dev, cp, nullptr); vkDestroyDescriptorPool(dev, pool, nullptr); vkDestroyPipelineLayout(dev, pl, nullptr);
    vkDestroyDescriptorSetLayout(dev, sl, nullptr);
    for (Buf* b : {&bA, &bB, &bC}) { vkDestroyBuffer(dev, b->b, nullptr); vkFreeMemory(dev, b->m, nullptr); }
    vkDestroyDevice(dev, nullptr);
    if (validation && messenger) { std::printf("  validation errors: %d\n", validationErrors); pass &= validationErrors == 0;
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT")); if (destroy) destroy(inst, messenger, nullptr); }
    vkDestroyInstance(inst, nullptr);
    std::printf("  %s\n", pass ? (coopRan ? "ALL PASSED, cooperative path included" : "PASSED, portable path only: this device cannot run the cooperative path")
                                : "FAILED");
    return pass ? 0 : 1;
}
