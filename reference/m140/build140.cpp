// Lesson 140's measuring program: nee.comp on the course's device. A floor lit by a small square lamp; every pixel's
// exact value from the point-to-rectangle form factor. Left half: BRDF sampling; right: next event estimation.
#include <RayTracing/AccelerationInputs.hpp>
#include <PathTracing/PathTracer.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
using namespace FRG::RayTracing;
using namespace FRG::PathTracing;
static int g_err = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { ++g_err; std::printf("    validation: %s\n", d->pMessage); }
    return VK_FALSE;
}
#define LOAD(n) auto n = (PFN_##n)vkGetDeviceProcAddr(dev, #n)
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* out = argc > 1 ? argv[1] : "v111";
    const uint32_t W = 256, H = 128, kBounces = 1, kSamples = 16;
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; mci.pfnUserCallback = cb;
    const char* layers[] = {"VK_LAYER_KHRONOS_validation"}; const char* ex[] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mci}; ici.pApplicationInfo = &ai;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = layers; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = ex;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) { std::printf("  no instance\n"); return 1; }
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceAccelerationStructurePropertiesKHR asProps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &asProps}; vkGetPhysicalDeviceProperties2(pd, &p2);
    VkPhysicalDeviceRayQueryFeaturesKHR rqq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR}; rqq.rayQuery = VK_TRUE;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asf{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rqq}; asf.accelerationStructure = VK_TRUE;
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &asf}; v12.bufferDeviceAddress = VK_TRUE;
    float pr = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &pr;
    const char* dex[] = {"VK_KHR_acceleration_structure", "VK_KHR_deferred_host_operations", "VK_KHR_ray_query"};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v12}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q; dci.enabledExtensionCount = 3; dci.ppEnabledExtensionNames = dex;
    VkDevice dev; if (vkCreateDevice(pd, &dci, nullptr, &dev)) { std::printf("  no device\n"); return 1; }
    VkQueue queue; vkGetDeviceQueue(dev, 0, 0, &queue);
    LOAD(vkGetAccelerationStructureBuildSizesKHR); LOAD(vkCreateAccelerationStructureKHR); LOAD(vkCmdBuildAccelerationStructuresKHR);
    LOAD(vkGetAccelerationStructureDeviceAddressKHR);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    auto memType = [&](uint32_t bits, VkMemoryPropertyFlags want) { for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i; return 0u; };
    struct Buf { VkBuffer b; VkDeviceMemory m; VkDeviceAddress a; };
    auto makeBuf = [&](VkDeviceSize size, VkBufferUsageFlags use, const void* data) {
        Buf r{}; VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = size; bi.usage = use | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        vkCreateBuffer(dev, &bi, nullptr, &r.b); VkMemoryRequirements req; vkGetBufferMemoryRequirements(dev, r.b, &req);
        VkMemoryAllocateFlagsInfo fl{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO}; fl.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &fl}; mai.allocationSize = req.size;
        mai.memoryTypeIndex = memType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(dev, &mai, nullptr, &r.m); vkBindBufferMemory(dev, r.b, r.m, 0);
        if (data) { void* p; vkMapMemory(dev, r.m, 0, size, 0, &p); std::memcpy(p, data, size); vkUnmapMemory(dev, r.m); }
        VkBufferDeviceAddressInfo da{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO}; da.buffer = r.b; r.a = vkGetBufferDeviceAddress(dev, &da);
        return r; };
    const VkBufferUsageFlags kInput = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    VkCommandPoolCreateInfo cpc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; vkCreateCommandPool(dev, &cpc, nullptr, &cp);
    auto submit = [&](auto record) {
        VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool = cp; ca.commandBufferCount = 1;
        VkCommandBuffer c; vkAllocateCommandBuffers(dev, &ca, &c); VkCommandBufferBeginInfo bg{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(c, &bg); record(c); vkEndCommandBuffer(c);
        VkSubmitInfo su{VK_STRUCTURE_TYPE_SUBMIT_INFO}; su.commandBufferCount = 1; su.pCommandBuffers = &c; vkQueueSubmit(queue, 1, &su, VK_NULL_HANDLE); vkQueueWaitIdle(queue); };
    const VkDeviceSize scratchAlign = asProps.minAccelerationStructureScratchOffsetAlignment;
    auto build = [&](VkAccelerationStructureTypeKHR type, VkAccelerationStructureGeometryKHR geom, uint32_t count, Buf& storage) {
        VkAccelerationStructureBuildGeometryInfoKHR bi{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        bi.type = type; bi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR; bi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        bi.geometryCount = 1; bi.pGeometries = &geom;
        VkAccelerationStructureBuildSizesInfoKHR sz{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        vkGetAccelerationStructureBuildSizesKHR(dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, &count, &sz);
        storage = makeBuf(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
        VkAccelerationStructureCreateInfoKHR ac{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR}; ac.buffer = storage.b; ac.size = sz.accelerationStructureSize; ac.type = type;
        VkAccelerationStructureKHR as; vkCreateAccelerationStructureKHR(dev, &ac, nullptr, &as);
        Buf scratch = makeBuf(sz.buildScratchSize + scratchAlign, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        bi.dstAccelerationStructure = as; bi.scratchData.deviceAddress = AlignUp(scratch.a, scratchAlign);
        VkAccelerationStructureBuildRangeInfoKHR range{}; range.primitiveCount = count; const VkAccelerationStructureBuildRangeInfoKHR* prange = &range;
        submit([&](VkCommandBuffer c) { vkCmdBuildAccelerationStructuresKHR(c, 1, &bi, &prange); });
        return as; };
    auto addressOf = [&](VkAccelerationStructureKHR as) { VkAccelerationStructureDeviceAddressInfoKHR ba{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ba.accelerationStructure = as; return vkGetAccelerationStructureDeviceAddressKHR(dev, &ba); };
    // The floor: one square, 100 across, at y = 0.
    const float fv[] = {-50.f, 0.f, -50.f,  50.f, 0.f, -50.f,  50.f, 0.f, 50.f,  -50.f, 0.f, 50.f};
    const uint32_t fi[] = {0, 1, 2, 0, 2, 3};
    Buf fvb = makeBuf(sizeof fv, kInput, fv), fib = makeBuf(sizeof fi, kInput, fi);
    TriangleMeshDesc floorMesh; floorMesh.vertexAddress = fvb.a; floorMesh.vertexCount = 4; floorMesh.vertexStride = 12; floorMesh.indexAddress = fib.a; floorMesh.indexCount = 6;
    const BlasGeometry gf = DescribeTriangles(floorMesh);
    Buf floorBuf; VkAccelerationStructureKHR floorAs = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, gf.geometry, gf.range.primitiveCount, floorBuf);
    const float lv[] = {-0.25f, 1.f, -0.25f,  0.25f, 1.f, -0.25f,  0.25f, 1.f, 0.25f,  -0.25f, 1.f, 0.25f};
    Buf lvb = makeBuf(sizeof lv, kInput, lv), lib = makeBuf(sizeof fi, kInput, fi);
    TriangleMeshDesc lampMesh = floorMesh; lampMesh.vertexAddress = lvb.a; lampMesh.indexAddress = lib.a;
    const BlasGeometry gl = DescribeTriangles(lampMesh);
    Buf lampBuf; VkAccelerationStructureKHR lampAs = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, gl.geometry, gl.range.primitiveCount, lampBuf);
    std::vector<VkAccelerationStructureInstanceKHR> insts;
    for (uint32_t i = 0; i < 2; ++i) { AsInstanceDesc d; d.transform = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; d.customIndex = i; d.blas = addressOf(i ? lampAs : floorAs);
      auto made = MakeInstance(d); if (!made) { std::printf("  instance refused\n"); return 1; } insts.push_back(*made); }
    Buf instBuf = makeBuf(insts.size() * sizeof(insts[0]), kInput, insts.data());
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR}; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances = VkAccelerationStructureGeometryInstancesDataKHR{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR};
    tg.geometry.instances.data.deviceAddress = instBuf.a;
    Buf tlasBuf; VkAccelerationStructureKHR tlas = build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(insts.size()), tlasBuf);
    // The frame
    VkImage img; VkDeviceMemory imgMem; VkImageView view;
    { VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM; ii.extent = {W, H, 1};
      ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
      vkCreateImage(dev, &ii, nullptr, &img); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, img, &r);
      VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = r.size; mai.memoryTypeIndex = memType(r.memoryTypeBits, 0);
      vkAllocateMemory(dev, &mai, nullptr, &imgMem); vkBindImageMemory(dev, img, imgMem, 0);
      VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = ii.format; vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      vkCreateImageView(dev, &vi, nullptr, &view); }
    VkDescriptorSetLayoutBinding lb[2]{{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}, {1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 2; dl.pBindings = lb; VkDescriptorSetLayout sl; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &sl);
    VkDescriptorPoolSize ps[2]{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1}};
    VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = 1; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VkDescriptorPool pool; vkCreateDescriptorPool(dev, &dp, nullptr, &pool);
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; sa.descriptorPool = pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &sl; VkDescriptorSet set; vkAllocateDescriptorSets(dev, &sa, &set);
    VkDescriptorImageInfo di{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR}; wa.accelerationStructureCount = 1; wa.pAccelerationStructures = &tlas;
    VkWriteDescriptorSet w[2]{}; for (int k = 0; k < 2; ++k) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = set; w[k].dstBinding = k; w[k].descriptorCount = 1; }
    w[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; w[0].pImageInfo = &di; w[1].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR; w[1].pNext = &wa;
    vkUpdateDescriptorSets(dev, 2, w, 0, nullptr);
    std::ifstream sf("nee.comp.spv", std::ios::binary); std::vector<char> code((std::istreambuf_iterator<char>(sf)), {});
    VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smi.codeSize = code.size(); smi.pCode = (const uint32_t*)code.data(); VkShaderModule sm; vkCreateShaderModule(dev, &smi, nullptr, &sm);
    const VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, 8};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &sl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
    VkPipelineLayout pl; vkCreatePipelineLayout(dev, &pli, nullptr, &pl);
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", nullptr};
    cpi.layout = pl; VkPipeline pipe; vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpi, nullptr, &pipe);
    // The engine plans the frame: rays, memory, workgroups.
    const PathTracerPlan plan = PlanPathTracer({W, H}, kSamples, kBounces, {8u, 8u, 1u});
    std::printf("  plan: %llu rays at most, %u x %u groups\n", (unsigned long long)plan.maxRaysPerFrame, plan.groups.x, plan.groups.y);
    Buf readback = makeBuf(W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, nullptr);
    submit([&](VkCommandBuffer c) {
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}; b.image = img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_GENERAL; b.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &set, 0, nullptr);
        const uint32_t pcv[2] = {kBounces, kSamples}; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 8, pcv);
        vkCmdDispatch(c, plan.groups.x, plan.groups.y, 1);
        b.oldLayout = VK_IMAGE_LAYOUT_GENERAL; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
        VkBufferImageCopy bc{}; bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); });
    std::vector<uint8_t> px(W * H * 4); { void* p; vkMapMemory(dev, readback.m, 0, px.size(), 0, &p); std::memcpy(px.data(), p, px.size()); vkUnmapMemory(dev, readback.m); }
    // The exact value of every pixel: albedo x emission x the point-to-rectangle form factor, from four signed corners.
    auto corner = [](double X, double Z) { return (X / std::sqrt(1 + X * X) * std::atan(Z / std::sqrt(1 + X * X)) + Z / std::sqrt(1 + Z * Z) * std::atan(X / std::sqrt(1 + Z * Z))) / (2 * 3.14159265358979); };
    auto signedCorner = [&](double x, double z) { return (x == 0 || z == 0) ? 0.0 : (x > 0 ? 1 : -1) * (z > 0 ? 1 : -1) * corner(std::fabs(x), std::fabs(z)); };
    auto exactAt = [&](double px_, double pz_) { const double x0 = -0.25 - px_, x1 = 0.25 - px_, z0 = -0.25 - pz_, z1 = 0.25 - pz_;
        return 0.5 * 8.0 * (signedCorner(x1, z1) - signedCorner(x0, z1) - signedCorner(x1, z0) + signedCorner(x0, z0)); };
    double exactMean = 0; int clipped = 0;
    for (uint32_t y = 0; y < H; ++y) for (uint32_t x = 0; x < W / 2; ++x) exactMean += exactAt(((x + 0.5) / (W / 2) - 0.5) * 2.0, ((y + 0.5) / H - 0.5) * 2.0);
    exactMean /= double((W / 2) * H);
    std::printf("  exact mean over a half: %.4f; at the centre %.4f, in a corner %.4f\n", exactMean, exactAt(0, 0), exactAt(-1, -1));
    for (int h = 0; h < 2; ++h) {
        double sum = 0, sq = 0; const uint32_t n = (W / 2) * H;
        for (uint32_t y = 0; y < H; ++y) for (uint32_t x = h * W / 2; x < (h + 1) * W / 2; ++x) { const double v = px[(y * W + x) * 4] / 255.0; sum += v; sq += v * v; clipped += px[(y * W + x) * 4] == 255; }
        const double mean = sum / n;
        // the noise: each pixel against its own exact value
        double err2 = 0;
        for (uint32_t y = 0; y < H; ++y) for (uint32_t x = h * W / 2; x < (h + 1) * W / 2; ++x) {
            const double e = exactAt(((x % (W / 2) + 0.5) / (W / 2) - 0.5) * 2.0, ((y + 0.5) / H - 0.5) * 2.0); const double d = px[(y * W + x) * 4] / 255.0 - e; err2 += d * d; }
        std::printf("  %s: mean %.4f (exact %.4f), spread %.4f, error per pixel (rms) %.4f\n", h ? "next event estimation" : "BRDF sampling        ", mean, exactMean, std::sqrt(sq / n - mean * mean), std::sqrt(err2 / n));
    }
    std::printf("  pixels clipped at white: %d\n", clipped);
    std::ofstream(std::string(out) + ".raw", std::ios::binary).write((const char*)px.data(), px.size());
    std::printf("  validation errors: %d\n", g_err);
    return g_err ? 1 : 0;
}
