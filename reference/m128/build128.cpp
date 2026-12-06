// Lesson 128: two hybrid frames in one command buffer, with the barriers the engine planned.
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/HybridFrame.hpp>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
using namespace FRG::RayTracing;
static int g_err = 0, g_sync = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { const char* id = d->pMessageIdName ? d->pMessageIdName : "?";
        if (std::strncmp(id, "SYNC-", 5) == 0) ++g_sync; else ++g_err; std::printf("    validation: %s — %.260s\n", id, d->pMessage ? d->pMessage : ""); }
    return VK_FALSE;
}
#define LOAD(n) auto n = (PFN_##n)vkGetDeviceProcAddr(dev, #n)
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* out = argc > 1 ? argv[1] : "frame"; const char* mode = argc > 2 ? argv[2] : "ok";
    auto is = [&](const char* m) { return std::strcmp(mode, m) == 0; };
    constexpr uint32_t N = 128;
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; mci.pfnUserCallback = cb;
    const char* layers[] = {"VK_LAYER_KHRONOS_validation"}; const char* ex[] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkValidationFeatureEnableEXT syncOn = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT}; vf.enabledValidationFeatureCount = 1; vf.pEnabledValidationFeatures = &syncOn;
    vf.pNext = &mci;                                   // instance -> validation features -> messenger
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &vf}; ici.pApplicationInfo = &ai;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = layers; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = ex;
    VkInstance inst; vkCreateInstance(&ici, nullptr, &inst);
    // A messenger in pNext only covers instance creation and destruction; without a
    // persistent one the layer prints its own messages and the count stays at zero.
    { auto mk = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT");
      VkDebugUtilsMessengerEXT dm; if (mk) mk(inst, &mci, nullptr, &dm); }
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rtProps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceAccelerationStructurePropertiesKHR asProps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR, &rtProps};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &asProps}; vkGetPhysicalDeviceProperties2(pd, &p2);
    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; v13.dynamicRendering = VK_TRUE; v13.synchronization2 = VK_TRUE;
    VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR, &v13}; rq.rayQuery = VK_TRUE;
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rtp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR, &v13}; rtp.rayTracingPipeline = VK_TRUE;
    rq.pNext = &rtp;   // so a barrier naming RAY_TRACING_SHADER is legal: the only question is synchronisation
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asf{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq}; asf.accelerationStructure = VK_TRUE;
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &asf}; v12.bufferDeviceAddress = VK_TRUE;
    float pr = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &pr;
    const char* dex[] = {"VK_KHR_acceleration_structure", "VK_KHR_ray_query", "VK_KHR_deferred_host_operations", "VK_KHR_ray_tracing_pipeline"};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v12}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q; dci.enabledExtensionCount = 4; dci.ppEnabledExtensionNames = dex;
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
    // the mesh: an arrow pointing along +x, so the way each instance turns is visible
    const float verts[] = {-0.25f, -0.18f, 0.f,   0.30f, 0.f, 0.f,   -0.25f, 0.18f, 0.f,   -0.25f, -0.06f, 0.f,   -0.25f, 0.06f, 0.f,   -0.45f, -0.06f, 0.f,   -0.45f, 0.06f, 0.f};
    const uint32_t idx[] = {0, 1, 2,   3, 4, 5,   5, 4, 6};
    Buf vb = makeBuf(sizeof(verts), kInput, verts), ib = makeBuf(sizeof(idx), kInput, idx);
    TriangleMeshDesc mesh; mesh.vertexAddress = vb.a; mesh.vertexCount = 7; mesh.vertexStride = 12; mesh.indexAddress = ib.a; mesh.indexCount = 9;
    for (const auto& m : ValidateTriangles(mesh)) std::printf("  mesh: %s\n", m.c_str());
    VkCommandPoolCreateInfo cpc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; vkCreateCommandPool(dev, &cpc, nullptr, &cp);
    auto submit = [&](auto record) {
        VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool = cp; ca.commandBufferCount = 1;
        VkCommandBuffer c; vkAllocateCommandBuffers(dev, &ca, &c); VkCommandBufferBeginInfo bg{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(c, &bg); record(c); vkEndCommandBuffer(c);
        VkSubmitInfo su{VK_STRUCTURE_TYPE_SUBMIT_INFO}; su.commandBufferCount = 1; su.pCommandBuffers = &c; vkQueueSubmit(queue, 1, &su, VK_NULL_HANDLE); vkQueueWaitIdle(queue); };
    const VkDeviceSize scratchAlign = asProps.minAccelerationStructureScratchOffsetAlignment;
    auto build = [&](VkAccelerationStructureTypeKHR type, std::vector<VkAccelerationStructureGeometryKHR> geoms, std::vector<uint32_t> counts, Buf& storage) {
        VkAccelerationStructureBuildGeometryInfoKHR bi{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        bi.type = type; bi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR; bi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        bi.geometryCount = uint32_t(geoms.size()); bi.pGeometries = geoms.data();           // geometry index = position here
        VkAccelerationStructureBuildSizesInfoKHR sz{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        vkGetAccelerationStructureBuildSizesKHR(dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &bi, counts.data(), &sz);
        storage = makeBuf(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
        VkAccelerationStructureCreateInfoKHR ac{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR}; ac.buffer = storage.b; ac.size = sz.accelerationStructureSize; ac.type = type;
        VkAccelerationStructureKHR as; vkCreateAccelerationStructureKHR(dev, &ac, nullptr, &as);
        Buf scratch = makeBuf(sz.buildScratchSize + scratchAlign, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        bi.dstAccelerationStructure = as; bi.scratchData.deviceAddress = AlignUp(scratch.a, scratchAlign);
        std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges(counts.size());
        for (size_t k = 0; k < counts.size(); ++k) { ranges[k] = {}; ranges[k].primitiveCount = counts[k]; }
        const VkAccelerationStructureBuildRangeInfoKHR* pr = ranges.data();
        submit([&](VkCommandBuffer c) { vkCmdBuildAccelerationStructuresKHR(c, 1, &bi, &pr); });
        return as; };
    auto blasAddress = [&](VkAccelerationStructureKHR as) { VkAccelerationStructureDeviceAddressInfoKHR ba{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ba.accelerationStructure = as; return vkGetAccelerationStructureDeviceAddressKHR(dev, &ba); };

    // the arrow's bottom level, built once before the frames: head opaque, shaft cut
    TriangleMeshDesc head = mesh; head.indexCount = 3;
    TriangleMeshDesc shaft = mesh; shaft.indexAddress = ib.a + 3 * sizeof(uint32_t); shaft.indexCount = 6; shaft.opaque = false;
    const BlasGeometry gh = DescribeTriangles(head), gs = DescribeTriangles(shaft);
    Buf arrowBuf; VkAccelerationStructureKHR arrow = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, {gh.geometry, gs.geometry},
                                                            {gh.range.primitiveCount, gs.range.primitiveCount}, arrowBuf);
    // two frames: the arrow moves; each frame's instance record waits in a staging buffer
    const std::array<float, 16> model[2] = {{2, 0, 0, 0,  0, 2, 0, 0,  0, 0, 2, 0,  0.3f, 0.35f, 0, 1},
                                             {2, 0, 0, 0,  0, 2, 0, 0,  0, 0, 2, 0,  0.1f, 0.35f, 0, 1}};
    VkAccelerationStructureInstanceKHR rec[2];
    for (int f = 0; f < 2; ++f) { AsInstanceDesc d; d.transform = model[f]; d.blas = blasAddress(arrow); rec[f] = *MakeInstance(d); }
    Buf instStage = makeBuf(sizeof(rec), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, rec);
    Buf instGpu = makeBuf(sizeof(rec[0]), kInput | VK_BUFFER_USAGE_TRANSFER_DST_BIT, nullptr);
    // the top level: created once, built in each frame's commands, a scratch buffer per build
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR}; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances = VkAccelerationStructureGeometryInstancesDataKHR{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR};
    tg.geometry.instances.data.deviceAddress = instGpu.a;
    VkAccelerationStructureBuildGeometryInfoKHR tbi{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    tbi.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR; tbi.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    tbi.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; tbi.geometryCount = 1; tbi.pGeometries = &tg;
    const uint32_t one = 1;
    VkAccelerationStructureBuildSizesInfoKHR tsz{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
    vkGetAccelerationStructureBuildSizesKHR(dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &tbi, &one, &tsz);
    Buf tlasBuf = makeBuf(tsz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
    VkAccelerationStructureCreateInfoKHR tac{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR}; tac.buffer = tlasBuf.b; tac.size = tsz.accelerationStructureSize; tac.type = tbi.type;
    VkAccelerationStructureKHR tlas; vkCreateAccelerationStructureKHR(dev, &tac, nullptr, &tlas);
    Buf scratch[2] = {makeBuf(tsz.buildScratchSize + scratchAlign, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr),
                      makeBuf(tsz.buildScratchSize + scratchAlign, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr)};
    // the backdrop, rasterised only; the frame; the compute pass's answers
    const float sq[] = {-1.3f, -1.3f, 0.f,  1.3f, -1.3f, 0.f,  1.3f, 1.3f, 0.f,  -1.3f, 1.3f, 0.f};
    const uint32_t sqi[] = {0, 1, 2,  0, 2, 3};
    const std::array<float, 16> backModel = {1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  0, 0, -0.6f, 1};
    Buf svb = makeBuf(sizeof(sq), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, sq), sib = makeBuf(sizeof(sqi), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, sqi);
    Buf avb = makeBuf(sizeof(verts), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, verts), aib = makeBuf(sizeof(idx), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, idx);
    Buf cells = makeBuf(32 * 32 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
    VkImage img; VkDeviceMemory imgMem; VkImageView view;
    { VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM; ii.extent = {N, N, 1};
      ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
      vkCreateImage(dev, &ii, nullptr, &img); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, img, &r);
      VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = r.size; mai.memoryTypeIndex = memType(r.memoryTypeBits, 0);
      vkAllocateMemory(dev, &mai, nullptr, &imgMem); vkBindImageMemory(dev, img, imgMem, 0);
      VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = ii.format; vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      vkCreateImageView(dev, &vi, nullptr, &view); }
    // one layout for both kinds of pass: the top level for fragment and compute, the answers for compute
    VkDescriptorSetLayoutBinding lb[2]{{0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                       {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 2; dl.pBindings = lb; VkDescriptorSetLayout sl; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &sl);
    VkDescriptorPoolSize ps[2]{{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}};
    VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = 1; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VkDescriptorPool pool; vkCreateDescriptorPool(dev, &dp, nullptr, &pool);
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; sa.descriptorPool = pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &sl; VkDescriptorSet set; vkAllocateDescriptorSets(dev, &sa, &set);
    VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR}; wa.accelerationStructureCount = 1; wa.pAccelerationStructures = &tlas;
    VkDescriptorBufferInfo cbi{cells.b, 0, VK_WHOLE_SIZE};
    VkWriteDescriptorSet w[2]{}; for (int k = 0; k < 2; ++k) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = set; w[k].dstBinding = k; w[k].descriptorCount = 1; }
    w[0].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR; w[0].pNext = &wa; w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[1].pBufferInfo = &cbi;
    vkUpdateDescriptorSets(dev, 2, w, 0, nullptr);
    VkPushConstantRange pcr{VK_SHADER_STAGE_VERTEX_BIT, 0, 128};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &sl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
    VkPipelineLayout pl; vkCreatePipelineLayout(dev, &pli, nullptr, &pl);
    auto module = [&](const char* path) { std::ifstream sf(path, std::ios::binary); std::vector<char> code((std::istreambuf_iterator<char>(sf)), {});
        VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smi.codeSize = code.size(); smi.pCode = (const uint32_t*)code.data(); VkShaderModule m; vkCreateShaderModule(dev, &smi, nullptr, &m); return m; };
    const VkShaderModule vs = module("scene.vert.spv");
    auto pipeline = [&](VkShaderModule fs) {
        VkPipelineShaderStageCreateInfo st[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
                                              {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
        VkVertexInputBindingDescription vb{0, 12, VK_VERTEX_INPUT_RATE_VERTEX}; VkVertexInputAttributeDescription va{0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0};
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO}; vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &vb; vi.vertexAttributeDescriptionCount = 1; vi.pVertexAttributeDescriptions = &va;
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkViewport vp{0, 0, float(N), float(N), 0, 1}; VkRect2D sc{{0, 0}, {N, N}};
        VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vps.viewportCount = 1; vps.pViewports = &vp; vps.scissorCount = 1; vps.pScissors = &sc;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo msi{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState cba{}; cba.colorWriteMask = 0xF;
        VkPipelineColorBlendStateCreateInfo cb2{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb2.attachmentCount = 1; cb2.pAttachments = &cba;
        const VkFormat fmt = VK_FORMAT_R8G8B8A8_UNORM;
        VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO}; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &fmt;
        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri}; gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vi; gp.pInputAssemblyState = &ia;
        gp.pViewportState = &vps; gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pColorBlendState = &cb2; gp.layout = pl;
        VkPipeline p = VK_NULL_HANDLE; vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gp, nullptr, &p); return p; };
    const VkPipeline pArrow = pipeline(module("arrow.frag.spv")), pBack = pipeline(module("backdrop.frag.spv"));
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, module("grid.comp.spv"), "main", nullptr}; cpi.layout = pl;
    VkPipeline pGrid; vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpi, nullptr, &pGrid);
    const float f0 = 1.7320508f, zn = 0.1f, zf = 10.f;
    const float P[16] = {f0, 0, 0, 0,  0, -f0, 0, 0,  0, 0, zf / (zn - zf), -1,  0, 0, zn * zf / (zn - zf), 0};
    float VP[16]; for (int c = 0; c < 4; ++c) for (int r = 0; r < 4; ++r) VP[c * 4 + r] = P[c * 4 + r] + (c == 3 ? -2.f * P[2 * 4 + r] : 0.f);
    // the plan: two frames, each four steps — and this run's version of it
    const std::vector<HybridStep> steps = {HybridStep::WriteInstances, HybridStep::BuildTlas, HybridStep::TraceFromFragment, HybridStep::TraceFromCompute,
                                           HybridStep::WriteInstances, HybridStep::BuildTlas, HybridStep::TraceFromFragment, HybridStep::TraceFromCompute};
    std::vector<HybridBarrier> plan = PlanHybridBarriers(steps);
    const VkPipelineStageFlags2 kTraceStages = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    for (auto& b : plan) {
        if (is("stage") && (b.dst.stage & VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT))   // the classic: "for ray tracing"
            b.dst.stage = (b.dst.stage & ~VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT) | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
        if (is("access") && (b.dst.stage & kTraceStages))
            b.dst.access = (b.dst.access & ~VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR) | VK_ACCESS_2_SHADER_READ_BIT;
        if (is("nowar")) b.src.stage &= ~kTraceStages;                                 // rebuild without waiting for last frame's traces
    }
    if (is("none")) plan.clear();
    const auto engineSays = ValidateHybridBarriers(steps, plan);
    std::printf("  %s: %zu planned barriers; the engine's validator reports %zu problem(s)%s%s\n", mode, plan.size(), engineSays.size(),
                engineSays.empty() ? "" : " — first: ", engineSays.empty() ? "" : engineSays.front().c_str());
    Buf rb = makeBuf(N * N * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, nullptr);
    submit([&](VkCommandBuffer c) {
        auto hybridBarrier = [&](uint32_t step) { for (const auto& b : plan) if (b.beforeStep == step) {
            VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2}; mb.srcStageMask = b.src.stage; mb.srcAccessMask = b.src.access; mb.dstStageMask = b.dst.stage; mb.dstAccessMask = b.dst.access;
            VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; di.memoryBarrierCount = 1; di.pMemoryBarriers = &mb; vkCmdPipelineBarrier2(c, &di); } };
        for (uint32_t f = 0; f < 2; ++f) {
            const uint32_t s0 = 4 * f;
            hybridBarrier(s0);                                                               // WriteInstances
            VkBufferCopy bc{f * sizeof(rec[0]), 0, sizeof(rec[0])}; vkCmdCopyBuffer(c, instStage.b, instGpu.b, 1, &bc);
            hybridBarrier(s0 + 1);                                                           // BuildTlas
            tbi.dstAccelerationStructure = tlas; tbi.scratchData.deviceAddress = AlignUp(scratch[f].a, scratchAlign);
            VkAccelerationStructureBuildRangeInfoKHR range{}; range.primitiveCount = 1; const VkAccelerationStructureBuildRangeInfoKHR* pr = &range;
            vkCmdBuildAccelerationStructuresKHR(c, 1, &tbi, &pr);
            hybridBarrier(s0 + 2);                                                           // TraceFromFragment: the raster pass
            VkImageMemoryBarrier2 ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
            ib.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; ib.srcAccessMask = f ? VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT : 0;
            ib.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; ib.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            ib.oldLayout = f ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED; ib.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ib.srcQueueFamilyIndex = ib.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; ib.image = img; ib.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            VkDependencyInfo idi{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; idi.imageMemoryBarrierCount = 1; idi.pImageMemoryBarriers = &ib; vkCmdPipelineBarrier2(c, &idi);
            VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}; ca.imageView = view; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = {{99 / 255.f, 119 / 255.f, 171 / 255.f, 1}};
            VkRenderingInfo rinfo{VK_STRUCTURE_TYPE_RENDERING_INFO}; rinfo.renderArea = {{0, 0}, {N, N}}; rinfo.layerCount = 1; rinfo.colorAttachmentCount = 1; rinfo.pColorAttachments = &ca;
            vkCmdBeginRendering(c, &rinfo);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &set, 0, nullptr);
            auto draw = [&](VkPipeline p, const std::array<float, 16>& m, Buf& v, Buf& i, uint32_t count) {
                float pc[32]; std::memcpy(pc, VP, 64); std::memcpy(pc + 16, m.data(), 64);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 128, pc);
                VkDeviceSize zero = 0; vkCmdBindVertexBuffers(c, 0, 1, &v.b, &zero); vkCmdBindIndexBuffer(c, i.b, 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(c, count, 1, 0, 0, 0); };
            draw(pBack, backModel, svb, sib, 6); draw(pArrow, model[f], avb, aib, 9);
            vkCmdEndRendering(c);
            hybridBarrier(s0 + 3);                                                           // TraceFromCompute
            VkBufferMemoryBarrier2 cb{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
            cb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; cb.srcAccessMask = f ? VK_ACCESS_2_SHADER_WRITE_BIT : 0;
            cb.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; cb.dstAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
            cb.srcQueueFamilyIndex = cb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; cb.buffer = cells.b; cb.size = VK_WHOLE_SIZE;
            VkDependencyInfo bdi{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; bdi.bufferMemoryBarrierCount = 1; bdi.pBufferMemoryBarriers = &cb; vkCmdPipelineBarrier2(c, &bdi);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, pGrid); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &set, 0, nullptr);
            vkCmdDispatch(c, 4, 4, 1);
        }
        // read back the last frame
        VkImageMemoryBarrier2 ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        ib.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; ib.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        ib.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; ib.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        ib.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ib.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        ib.srcQueueFamilyIndex = ib.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; ib.image = img; ib.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkMemoryBarrier2 hb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2}; hb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; hb.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
        hb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; hb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; di.memoryBarrierCount = 1; di.pMemoryBarriers = &hb; di.imageMemoryBarrierCount = 1; di.pImageMemoryBarriers = &ib; vkCmdPipelineBarrier2(c, &di);
        VkBufferImageCopy rc{}; rc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; rc.imageExtent = {N, N, 1}; vkCmdCopyImageToBuffer(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.b, 1, &rc); });
    void* p; vkMapMemory(dev, rb.m, 0, N * N * 4, 0, &p); std::ofstream(std::string(out) + ".raw", std::ios::binary).write((const char*)p, N * N * 4); vkUnmapMemory(dev, rb.m);
    uint32_t shadowedCells = 0; vkMapMemory(dev, cells.m, 0, 32 * 32 * 4, 0, &p); for (int i = 0; i < 32 * 32; ++i) shadowedCells += ((uint32_t*)p)[i];
    std::printf("  %s: %u of 1024 grid cells in shadow; validation errors %d, synchronization hazards %d\n", mode, shadowedCells, g_err, g_sync);
    return 0;
}
