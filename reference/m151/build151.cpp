// Lesson 151's measuring program: denoise.comp on the course's device. Lesson 146's scene, one noisy RIS estimate a pixel, then the
// à-trous filter; every band against the exact values, and the GPU's filter against the engine's ATrousIteration on the CPU.
#include <RayTracing/AccelerationInputs.hpp>
#include <PathTracing/Denoiser.hpp>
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
    const char* out = argc > 1 ? argv[1] : "v122";
    const uint32_t W = 256, H = 128, kBounces = 1, kSamples = 4;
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
    // The box: Lesson 134's unit box, scaled by its instance to x in [-0.5, 0.5], y in [0.25, 0.55], z in [-0.35, 0.35].
    const float quads[6][4][3] = {
        {{-1,-1,-1},{1,-1,-1},{1,-1,1},{-1,-1,1}}, {{-1,1,-1},{1,1,-1},{1,1,1},{-1,1,1}},
        {{-1,-1,-1},{-1,1,-1},{-1,1,1},{-1,-1,1}}, {{1,-1,-1},{1,1,-1},{1,1,1},{1,-1,1}},
        {{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1}}, {{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}}};
    std::vector<float> bv; std::vector<uint32_t> bix;
    for (uint32_t f = 0; f < 6; ++f) { for (const auto& c : quads[f]) bv.insert(bv.end(), {c[0], c[1], c[2]}); for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) bix.push_back(f * 4 + k); }
    Buf bvb = makeBuf(bv.size() * 4, kInput, bv.data()), bib = makeBuf(bix.size() * 4, kInput, bix.data());
    TriangleMeshDesc boxMesh; boxMesh.vertexAddress = bvb.a; boxMesh.vertexCount = 24; boxMesh.vertexStride = 12; boxMesh.indexAddress = bib.a; boxMesh.indexCount = 36;
    const BlasGeometry gbx = DescribeTriangles(boxMesh);
    Buf boxBuf; VkAccelerationStructureKHR boxAs = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, gbx.geometry, gbx.range.primitiveCount, boxBuf);
    std::vector<VkAccelerationStructureInstanceKHR> insts;
    for (uint32_t i = 0; i < 2; ++i) { AsInstanceDesc d; d.customIndex = i; d.blas = addressOf(i ? boxAs : floorAs);
      d.transform = i ? std::array<float, 16>{0.5f,0,0,0, 0,0.15f,0,0, 0,0,0.35f,0, 0,0.4f,0,1} : std::array<float, 16>{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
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
    VkDescriptorSetLayoutBinding lb[3]{{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}, {1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}, {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 3; dl.pBindings = lb; VkDescriptorSetLayout sl; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &sl);
    VkDescriptorPoolSize ps[3]{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}};
    VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = 1; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VkDescriptorPool pool; vkCreateDescriptorPool(dev, &dp, nullptr, &pool);
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; sa.descriptorPool = pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &sl; VkDescriptorSet set; vkAllocateDescriptorSets(dev, &sa, &set);
    VkDescriptorImageInfo di{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR}; wa.accelerationStructureCount = 1; wa.pAccelerationStructures = &tlas;
    VkWriteDescriptorSet w[2]{}; for (int k = 0; k < 2; ++k) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = set; w[k].dstBinding = k; w[k].descriptorCount = 1; }
    w[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; w[0].pImageInfo = &di; w[1].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR; w[1].pNext = &wa;
    vkUpdateDescriptorSets(dev, 2, w, 0, nullptr);
    const VkDeviceSize imgBytes = 4ull * 32768ull * sizeof(float);            // noisy, depth, ping, pong
    Buf imgBuf = makeBuf(imgBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
    { VkDescriptorBufferInfo bi{imgBuf.b, 0, imgBytes};
      VkWriteDescriptorSet rw{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; rw.dstSet = set; rw.dstBinding = 2; rw.descriptorCount = 1; rw.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; rw.pBufferInfo = &bi;
      vkUpdateDescriptorSets(dev, 1, &rw, 0, nullptr); }
    std::ifstream sf("denoise.comp.spv", std::ios::binary); std::vector<char> code((std::istreambuf_iterator<char>(sf)), {});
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
        auto dispatch = [&](uint32_t pass, uint32_t iteration) {
            const uint32_t pcv[2] = {pass, iteration}; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 8, pcv);
            vkCmdDispatch(c, plan.groups.x, plan.groups.y, 1);
            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER}; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
            vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr); };
        dispatch(0u, 0u);                                          // render
        for (uint32_t it = 0; it < 5u; ++it) dispatch(1u, it);     // five filter passes
        dispatch(2u, 5u);                                          // output, after five
        b.oldLayout = VK_IMAGE_LAYOUT_GENERAL; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
        VkBufferImageCopy bc{}; bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); });
    std::vector<uint8_t> px(W * H * 4); { void* p; vkMapMemory(dev, readback.m, 0, px.size(), 0, &p); std::memcpy(px.data(), p, px.size()); vkUnmapMemory(dev, readback.m); }
    const float kLights[32][4] = {
        {-2.9062f, 1.2000f, -2.0000f, 0.0900f},
        {-0.8438f, 1.6810f, 0.4721f, 1.1273f},
        {1.2188f, 2.1620f, -1.0557f, 0.8670f},
        {-2.7188f, 1.3430f, 1.4164f, 0.6543f},
        {-0.6562f, 1.8240f, -0.1115f, 0.4845f},
        {1.4062f, 2.3050f, -1.6393f, 0.3528f},
        {-2.5312f, 1.4860f, 0.8328f, 0.2542f},
        {-0.4688f, 1.9670f, -0.6950f, 0.1840f},
        {1.5938f, 2.4480f, 1.7771f, 0.1373f},
        {-2.3438f, 1.6290f, 0.2492f, 0.1094f},
        {-0.2812f, 2.1100f, -1.2786f, 0.0954f},
        {1.7812f, 1.2910f, 1.1935f, 0.0906f},
        {-2.1562f, 1.7720f, -0.3344f, 1.4033f},
        {-0.0938f, 2.2530f, -1.8622f, 1.0965f},
        {1.9688f, 1.4340f, 0.6099f, 0.8417f},
        {-1.9688f, 1.9150f, -0.9180f, 0.6339f},
        {0.0938f, 2.3960f, 1.5542f, 0.4685f},
        {2.1562f, 1.5770f, 0.0263f, 0.3405f},
        {-1.7812f, 2.0580f, -1.5016f, 0.2453f},
        {0.2812f, 1.2390f, 0.9706f, 0.1778f},
        {2.3438f, 1.7200f, -0.5573f, 0.1335f},
        {-1.5938f, 2.2010f, 1.9149f, 0.1073f},
        {0.4688f, 1.3820f, 0.3870f, 0.0945f},
        {2.5312f, 1.8630f, -1.1409f, 0.0904f},
        {-1.4062f, 2.3440f, 1.3313f, 1.3673f},
        {0.6562f, 1.5250f, -0.1966f, 1.0664f},
        {2.7188f, 2.0060f, -1.7245f, 0.8169f},
        {-1.2188f, 2.4870f, 0.7477f, 0.6140f},
        {0.8438f, 1.6680f, -0.7802f, 0.4528f},
        {2.9062f, 2.1490f, 1.6919f, 0.3287f},
        {-1.0312f, 1.3300f, 0.1641f, 0.2367f},
        {1.0312f, 1.8110f, -1.3638f, 0.1720f}};
    // The exact value of every pixel: the floor, or the box's top where the box is; every light, times whether the box hides it.
    auto hidden = [&](double px_, double pz_, int k) {       // does the segment from the floor point to light k cross the box?
        const double o[3] = {px_, 0.0, pz_}, d[3] = {kLights[k][0] - px_, kLights[k][1], kLights[k][2] - pz_};
        const double lo[3] = {-0.5, 0.25, -0.35}, hi[3] = {0.5, 0.55, 0.35}; double tn = 0.0, tf = 1.0;
        for (int a = 0; a < 3; ++a) { if (std::fabs(d[a]) < 1e-12) { if (o[a] < lo[a] || o[a] > hi[a]) return false; continue; }
            double t0 = (lo[a] - o[a]) / d[a], t1 = (hi[a] - o[a]) / d[a]; if (t0 > t1) std::swap(t0, t1); tn = std::max(tn, t0); tf = std::min(tf, t1); }
        return tn <= tf; };
    auto exactAt = [&](double px_, double pz_) {
        const bool onBox = std::fabs(px_) <= 0.5 && std::fabs(pz_) <= 0.35; const double py = onBox ? 0.55 : 0.0; double L = 0.0;
        for (int k = 0; k < 32; ++k) { const double dx = kLights[k][0] - px_, dy = kLights[k][1] - py, dz = kLights[k][2] - pz_, d2 = dx * dx + dy * dy + dz * dz;
            if (!onBox && hidden(px_, pz_, k)) continue; L += 0.5 / 3.14159265358979 * kLights[k][3] * std::max(dy, 0.0) / std::sqrt(d2) / d2; }
        return L; };
    std::vector<float> exactImg(W * H);
    double em = 0, eq = 0;
    for (uint32_t y = 0; y < H; ++y) for (uint32_t x = 0; x < 64; ++x) { const double e = exactAt((x + 0.5) / 64.0 * 2 - 1, (y + 0.5) / 128.0 * 2 - 1); em += e; eq += e * e;
        for (int b = 0; b < 4; ++b) exactImg[y * W + b * 64 + x] = float(e); }
    em /= 64.0 * H;
    std::printf("  exact: mean %.4f, spread across the image %.4f\n", em, std::sqrt(eq / (64.0 * H) - em * em));
    // The GPU's filter against the engine's, band by band, on the GPU's own noisy input.
    std::vector<float> gpuImg(4u * 32768u); { void* p; vkMapMemory(dev, imgBuf.m, 0, imgBytes, 0, &p); std::memcpy(gpuImg.data(), p, imgBytes); vkUnmapMemory(dev, imgBuf.m); }
    int filterMismatch = 0, worstFilter = 0;
    for (int b = 1; b < 4; ++b) {
        const uint32_t passes = b == 3 ? 2u : 5u; const bool guided = b >= 2;
        std::vector<float> in(64 * 128), outv(64 * 128), depth(64 * 128), grad(64 * 128, 0.0f); std::vector<Vec3> nrm(64 * 128, Vec3{0, 1, 0});
        for (uint32_t y = 0; y < 128; ++y) for (uint32_t x = 0; x < 64; ++x) { in[y * 64 + x] = gpuImg[y * 256 + b * 64 + x]; depth[y * 64 + x] = gpuImg[32768 + y * 256 + b * 64 + x]; }
        const DenoiserGuides g{depth, nrm, grad, 1.0f, 128.0f};
        for (uint32_t it = 0; it < passes; ++it) { ATrousIteration(in, outv, 64, 128, it, guided ? &g : nullptr); in.swap(outv); }
        for (uint32_t y = 0; y < 128; ++y) for (uint32_t x = 0; x < 64; ++x) {
            const int cpu = int(std::lround(std::min(1.0f, std::max(0.0f, in[y * 64 + x])) * 255.0f)), gpu = px[(y * W + b * 64 + x) * 4];
            const int d = std::abs(cpu - gpu); worstFilter = std::max(worstFilter, d); filterMismatch += d > 1; }
    }
    std::printf("  the GPU's filter against the engine's ATrousIteration: %d pixels differ by more than 1 (worst %d)\n", filterMismatch, worstFilter);
    // Each band: overall error, and error within 3 pixels of the box's outline (u 16..48, v 41.6..86.4) — where a blur does its damage.
    const char* names[4] = {"A noisy          ", "B 5 passes, blur ", "C 5 passes, depth", "D 2 passes, depth"};
    for (int b = 0; b < 4; ++b) { double sum = 0, sq = 0, err = 0, eErr = 0; int eN = 0; const double n = 64.0 * H;
        for (uint32_t y = 0; y < H; ++y) for (uint32_t x = b * 64u; x < b * 64u + 64u; ++x) {
            const double v = px[(y * W + x) * 4] / 255.0, e = exactImg[y * W + x], d = v - e; sum += v; sq += v * v; err += d * d;
            const double u = x % 64 + 0.5, vv = y + 0.5;
            const double du = std::min(std::fabs(u - 16.0), std::fabs(u - 48.0)), dv = std::min(std::fabs(vv - 41.6), std::fabs(vv - 86.4));
            const bool inU = u > 16.0 && u < 48.0, inV = vv > 41.6 && vv < 86.4;
            const double dist = (inU && inV) ? std::min(du, dv) : (inU ? dv : inV ? du : std::sqrt(du * du + dv * dv));
            if (dist <= 3.0) { eErr += d * d; ++eN; } }
        const double m = sum / n;
        std::printf("  %s mean %.4f, spread %.4f, error per pixel %.4f; near the box's edge %.4f\n", names[b], m, std::sqrt(std::max(0.0, sq / n - m * m)), std::sqrt(err / n), std::sqrt(eErr / eN)); }
    std::ofstream(std::string(out) + ".raw", std::ios::binary).write((const char*)px.data(), px.size());
    std::printf("  validation errors: %d\n", g_err);
    return g_err ? 1 : 0;
}
