// Builds a real BLAS and TLAS with the engine's AccelerationInputs and traces one
// ray per pixel with a ray query. --bug copies each transform's first twelve
// floats as they lie: the classic column-major/row-major mistake.
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/RtPipelineBuilder.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
using namespace FRG::Shaders;
using namespace FRG::RayTracing;
static int g_err = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { ++g_err; std::printf("    validation: %s\n", d->pMessageIdName ? d->pMessageIdName : "?"); }
    return VK_FALSE;
}
#define LOAD(n) auto n = (PFN_##n)vkGetDeviceProcAddr(dev, #n)
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* out = argc > 1 ? argv[1] : "frame"; const char* mode = argc > 2 ? argv[2] : "ok"; const bool bug = false;
    constexpr uint32_t N = 64;
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; mci.pfnUserCallback = cb;
    const char* layers[] = {"VK_LAYER_KHRONOS_validation"}; const char* ex[] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mci}; ici.pApplicationInfo = &ai;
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
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR}; rq.rayTracingPipeline = VK_TRUE;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asf{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq}; asf.accelerationStructure = VK_TRUE;
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &asf}; v12.bufferDeviceAddress = VK_TRUE;
    float pr = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &pr;
    const char* dex[] = {"VK_KHR_acceleration_structure", "VK_KHR_ray_tracing_pipeline", "VK_KHR_deferred_host_operations"};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v12}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q; dci.enabledExtensionCount = 3; dci.ppEnabledExtensionNames = dex;
    VkDevice dev; if (vkCreateDevice(pd, &dci, nullptr, &dev)) { std::printf("  no device\n"); return 1; }
    VkQueue queue; vkGetDeviceQueue(dev, 0, 0, &queue);
    LOAD(vkGetAccelerationStructureBuildSizesKHR); LOAD(vkCreateAccelerationStructureKHR); LOAD(vkCmdBuildAccelerationStructuresKHR);
    LOAD(vkGetAccelerationStructureDeviceAddressKHR); LOAD(vkCreateRayTracingPipelinesKHR); LOAD(vkGetRayTracingShaderGroupHandlesKHR); LOAD(vkCmdTraceRaysKHR);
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
        VkAccelerationStructureBuildRangeInfoKHR range{}; range.primitiveCount = count; const VkAccelerationStructureBuildRangeInfoKHR* pr = &range;
        submit([&](VkCommandBuffer c) { vkCmdBuildAccelerationStructuresKHR(c, 1, &bi, &pr); });
        return as; };
    const BlasGeometry bg = DescribeTriangles(mesh);
    Buf blasBuf; VkAccelerationStructureKHR blas = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg.geometry, bg.range.primitiveCount, blasBuf);
    VkAccelerationStructureDeviceAddressInfoKHR bai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR}; bai.accelerationStructure = blas;
    const VkDeviceAddress blasAddr = vkGetAccelerationStructureDeviceAddressKHR(dev, &bai);
    // three instances: column-major transforms, a turn about z and a move
    auto T = [](float deg, float x, float y) { const float c = std::cos(deg * 3.14159265f / 180.f), s = std::sin(deg * 3.14159265f / 180.f);
        return std::array<float, 16>{c, s, 0, 0,  -s, c, 0, 0,  0, 0, 1, 0,  x, y, 0, 1}; };
    const std::array<float, 16> tf[3] = {T(0.f, -0.45f, 0.45f), T(90.f, 0.45f, 0.40f), T(225.f, 0.f, -0.45f)};
    std::vector<VkAccelerationStructureInstanceKHR> insts;
    for (uint32_t i = 0; i < 3; ++i) {
        AsInstanceDesc d; d.transform = tf[i]; d.customIndex = i; d.blas = blasAddr;
        d.sbtOffset = std::strcmp(mode, "samesbt") == 0 ? 0u : i;   // each arrow its own hit group — or, the mistake, all the first
        auto inst = MakeInstance(d); if (!inst) { std::printf("  instance %u refused\n", i); return 1; }
        if (bug) std::memcpy(inst->transform.matrix, tf[i].data(), sizeof(inst->transform.matrix));   // the mistake
        insts.push_back(*inst);
    }
    Buf instBuf = makeBuf(insts.size() * sizeof(insts[0]), kInput, insts.data());
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR}; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances = VkAccelerationStructureGeometryInstancesDataKHR{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR};
    tg.geometry.instances.data.deviceAddress = instBuf.a;
    Buf tlasBuf; VkAccelerationStructureKHR tlas = build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(insts.size()), tlasBuf);
    // the frame
    VkImage img; VkDeviceMemory imgMem; VkImageView view;
    { VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM; ii.extent = {N, N, 1};
      ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
      vkCreateImage(dev, &ii, nullptr, &img); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, img, &r);
      VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = r.size; mai.memoryTypeIndex = memType(r.memoryTypeBits, 0);
      vkAllocateMemory(dev, &mai, nullptr, &imgMem); vkBindImageMemory(dev, img, imgMem, 0);
      VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = ii.format; vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      vkCreateImageView(dev, &vi, nullptr, &view); }
    const VkShaderStageFlags kStages = VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_MISS_BIT_KHR;
    VkDescriptorSetLayoutBinding lb[2]{{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, kStages, nullptr}, {1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1, kStages, nullptr}};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 2; dl.pBindings = lb; VkDescriptorSetLayout sl; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &sl);
    VkDescriptorPoolSize ps[2]{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1}};
    VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = 1; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VkDescriptorPool pool; vkCreateDescriptorPool(dev, &dp, nullptr, &pool);
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; sa.descriptorPool = pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &sl; VkDescriptorSet set; vkAllocateDescriptorSets(dev, &sa, &set);
    VkDescriptorImageInfo di{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR}; wa.accelerationStructureCount = 1; wa.pAccelerationStructures = &tlas;
    VkWriteDescriptorSet w[2]{}; for (int k = 0; k < 2; ++k) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = set; w[k].dstBinding = k; w[k].descriptorCount = 1; }
    w[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; w[0].pImageInfo = &di; w[1].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR; w[1].pNext = &wa;
    vkUpdateDescriptorSets(dev, 2, w, 0, nullptr);
    auto module = [&](const char* path) { std::ifstream sf(path, std::ios::binary); std::vector<char> code((std::istreambuf_iterator<char>(sf)), {});
        VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smi.codeSize = code.size(); smi.pCode = (const uint32_t*)code.data(); VkShaderModule m; vkCreateShaderModule(dev, &smi, nullptr, &m); return m; };
    // the pipeline, from the engine's builder
    RtPipelineBuilder b;
    const uint32_t rg = b.AddShader(module("gen.rgen.spv"), ShaderStage::RayGeneration);
    const uint32_t ms = b.AddShader(module("sky.rmiss.spv"), ShaderStage::Miss);
    const uint32_t hr = b.AddShader(module("hit_red.rchit.spv"), ShaderStage::ClosestHit);
    const uint32_t hg = b.AddShader(module("hit_green.rchit.spv"), ShaderStage::ClosestHit);
    const uint32_t hb = b.AddShader(module("hit_blue.rchit.spv"), ShaderStage::ClosestHit);
    b.AddGeneralGroup(rg); b.AddGeneralGroup(ms);
    b.AddTriangleHitGroup(hr); b.AddTriangleHitGroup(hg); b.AddTriangleHitGroup(hb);     // groups 2, 3, 4
    for (const auto& m : b.Validate(rtProps.maxRayRecursionDepth)) std::printf("  builder: %s\n", m.c_str());
    RtPipelineAssembly assembly;
    AssembleRayTracingPipeline(b.Desc(), {}, VK_NULL_HANDLE, assembly);
    std::vector<VkPipelineShaderStageCreateInfo>& stages = assembly.stages;
    std::vector<VkRayTracingShaderGroupCreateInfoKHR>& groups = assembly.groups;
    if (std::strcmp(mode, "zeroed") == 0)          // the classic: groups value-initialised, unused fields left at 0
        for (auto& g : groups) { const VkRayTracingShaderGroupTypeKHR t = g.type; const uint32_t gs = g.generalShader, c = g.closestHitShader; g = VkRayTracingShaderGroupCreateInfoKHR{}; g.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR; g.type = t;
            if (t == VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR) g.generalShader = gs; else g.closestHitShader = c; }
    if (std::strcmp(mode, "missflag") == 0) stages[ms].stage = VK_SHADER_STAGE_RAYGEN_BIT_KHR;
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &sl; VkPipelineLayout pl; vkCreatePipelineLayout(dev, &pli, nullptr, &pl);
    VkRayTracingPipelineCreateInfoKHR rpi{VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR};
    rpi.stageCount = uint32_t(stages.size()); rpi.pStages = stages.data(); rpi.groupCount = uint32_t(groups.size()); rpi.pGroups = groups.data();
    rpi.maxPipelineRayRecursionDepth = b.Desc().maxRecursionDepth; rpi.layout = pl;
    VkPipeline pipe = VK_NULL_HANDLE; const VkResult pr2 = vkCreateRayTracingPipelinesKHR(dev, VK_NULL_HANDLE, VK_NULL_HANDLE, 1, &rpi, nullptr, &pipe);
    std::printf("  %s: pipeline creation returned %d\n", mode, int(pr2));
    if (pr2 != VK_SUCCESS || !pipe) { std::printf("  %s: validation errors %d\n", mode, g_err); return 0; }
    // a minimal binding table: one handle per region, each region at the base alignment
    // the table, entirely from the engine: plan, check at its real address, fill
    SbtLimits lim; lim.handleSize = rtProps.shaderGroupHandleSize; lim.handleAlignment = rtProps.shaderGroupHandleAlignment;
    lim.baseAlignment = rtProps.shaderGroupBaseAlignment; lim.maxStride = rtProps.maxShaderGroupStride;
    const SbtLayout L = PlanSbt(lim, 1, 3, 0);
    std::vector<std::byte> handles(5 * lim.handleSize);
    vkGetRayTracingShaderGroupHandlesKHR(dev, pipe, 0, 5, handles.size(), handles.data());
    std::vector<std::byte> table(L.totalSize);
    const uint32_t missG[] = {1}, hitG[] = {2, 3, 4};
    if (!FillSbt(table, L, lim, handles, 0, missG, hitG, {})) { std::printf("  FillSbt refused\n"); return 1; }
    Buf sbt = makeBuf(table.size() + 2 * lim.baseAlignment, VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR, nullptr);
    VkDeviceAddress sbtBase = AlignUp(sbt.a, lim.baseAlignment);
    if (std::strcmp(mode, "misaligned") == 0) sbtBase += 16;                      // the mistake: the table itself off the base alignment
    { void* p; vkMapMemory(dev, sbt.m, 0, table.size() + 2 * lim.baseAlignment, 0, &p); std::memcpy((uint8_t*)p + (sbtBase - sbt.a), table.data(), table.size()); vkUnmapMemory(dev, sbt.m); }
    for (const auto& m : ValidateSbt(L, lim, sbtBase)) std::printf("  ValidateSbt: %s\n", m.c_str());
    auto R = [&](const SbtRegion& g) { return VkStridedDeviceAddressRegionKHR{g.size ? sbtBase + g.offset : 0, g.stride, g.size}; };
    VkStridedDeviceAddressRegionKHR rgR = R(L.raygen), msR = R(L.miss), hitR = R(L.hit), callR{};
    if (std::strcmp(mode, "stride") == 0) { hitR.stride *= 2; hitR.size *= 2; }  // the mistake: traced at a stride the table was not written with
    if (std::strcmp(mode, "raygensize") == 0) rgR.size = L.totalSize;            // the mistake: VUID 04023
    const uint32_t hs = lim.handleSize; const VkDeviceSize region = L.raygen.size;
    Buf rb = makeBuf(N * N * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, nullptr);
    submit([&](VkCommandBuffer c) {
        VkImageMemoryBarrier ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}; ib.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; ib.newLayout = VK_IMAGE_LAYOUT_GENERAL; ib.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        ib.srcQueueFamilyIndex = ib.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; ib.image = img; ib.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, 0, 0, nullptr, 0, nullptr, 1, &ib);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipe); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pl, 0, 1, &set, 0, nullptr);
        vkCmdTraceRaysKHR(c, &rgR, &msR, &hitR, &callR, N, N, 1);
        ib.oldLayout = VK_IMAGE_LAYOUT_GENERAL; ib.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; ib.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; ib.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_RAY_TRACING_SHADER_BIT_KHR, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &ib);
        VkBufferImageCopy rc{}; rc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; rc.imageExtent = {N, N, 1}; vkCmdCopyImageToBuffer(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.b, 1, &rc); });
    void* p; vkMapMemory(dev, rb.m, 0, N * N * 4, 0, &p); std::ofstream(std::string(out) + ".raw", std::ios::binary).write((const char*)p, N * N * 4);
    std::printf("  %s: handle %u bytes, region %llu; validation errors %d\n", mode, hs, (unsigned long long)region, g_err);
    return 0;
}
