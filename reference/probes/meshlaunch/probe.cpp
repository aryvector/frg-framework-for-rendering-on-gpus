// Which task workgroups a mesh-shading draw really runs, on whatever GPU this runs on. Made for Lesson 90b, whose meadow
// launches 81920 task workgroups (one a plot): on an AMD Radeon RX 9070 XT under Windows (driver 2.0.416, 24 November)
// no plot past about number 16384 was drawn, though the driver reports 4294967295 workgroups on the X axis. This program
// launches the same 81920 workgroups in several shapes and counts, for each, which ones ran: each task workgroup sets
// its number's bit, and launches one mesh workgroup that sets the same bit in a second half. Nothing is drawn.
//   Standalone, needing only the Vulkan SDK: g++ -std=c++20 probe.cpp -lvulkan (probe.sh), or ProbeMeshLaunch.bat.
//   usage: meshlaunch_probe TASKSPV MESHSPV     prints the report; exit code 0 if every shape ran every workgroup.
#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {
constexpr uint32_t kAll = 81920;          // Lesson 90b's plots: 320 x 256
constexpr uint32_t kWords = kAll / 32;    // bits a half of the buffer
constexpr uint32_t kMesh = kWords;        // the mesh half starts here, in words (count.mesh's kMesh)

struct Shape { uint32_t x, y, z, draws; };
// Every shape covers its x * y * z * draws numbers from 0. The first is Lesson 90b's on a GPU reporting a 32-bit X
// axis; the next are the splits an app could choose instead; the last ones find where a single row stops.
const Shape kShapes[] = {
    {81920, 1, 1, 1}, {40960, 2, 1, 1}, {16384, 5, 1, 1}, {8192, 10, 1, 1}, {320, 256, 1, 1}, {1, 65535, 1, 1},
    {16384, 1, 1, 5}, {8192, 1, 1, 10},
    {16384, 1, 1, 1}, {16385, 1, 1, 1}, {32768, 1, 1, 1}, {65535, 1, 1, 1},
};

std::vector<uint32_t> ReadSpirv(const char* path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate); if (!f) return {};
    const size_t n = size_t(f.tellg()); std::vector<uint32_t> w(n / 4); f.seekg(0); f.read(reinterpret_cast<char*>(w.data()), std::streamsize(n)); return w;
}
#define CHECK_VK(x) do { const VkResult r_ = (x); if (r_ != VK_SUCCESS) { std::printf("  %s failed: %d\n", #x, int(r_)); return 2; } } while (0)

// "0 to 16383", or "0 to 99, 200 to 16383": the runs of set bits among the first n, at most six of them shown.
std::string Runs(const uint32_t* bits, uint32_t n) {
    std::string out; int shown = 0, runs = 0;
    for (uint32_t i = 0; i < n;) {
        if (!((bits[i >> 5] >> (i & 31)) & 1u)) { ++i; continue; }
        uint32_t j = i; while (j + 1 < n && ((bits[(j + 1) >> 5] >> ((j + 1) & 31)) & 1u)) ++j;
        ++runs;
        if (shown < 6) { out += (out.empty() ? "" : ", ") + std::to_string(i) + (j > i ? " to " + std::to_string(j) : ""); ++shown; }
        i = j + 1;
    }
    if (runs > shown) out += ", and " + std::to_string(runs - shown) + " more runs";
    return out.empty() ? "none" : out;
}
uint32_t Count(const uint32_t* bits, uint32_t n) {
    uint32_t c = 0; for (uint32_t i = 0; i < n; ++i) c += (bits[i >> 5] >> (i & 31)) & 1u; return c;
}
} // namespace

int main(int argc, char** argv) {
    if (argc < 3) { std::printf("  usage: meshlaunch_probe count.task.spv count.mesh.spv\n"); return 2; }
    const std::vector<uint32_t> taskCode = ReadSpirv(argv[1]), meshCode = ReadSpirv(argv[2]);
    if (taskCode.empty() || meshCode.empty()) { std::printf("  the SPIR-V files could not be read\n"); return 2; }

    // ---- An instance, with the validation layer if it is installed: every error it reports is counted ----
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &ai;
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
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    if (validation) { const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst, "vkCreateDebugUtilsMessengerEXT"));
                      if (create) create(inst, &dmi, nullptr, &messenger); }
    std::printf("  validation layer: %s\n", validation && messenger ? "on" : "not installed: errors in the API calls would go unreported");

    // ---- The first device with task and mesh shaders ----
    uint32_t nd = 0; vkEnumeratePhysicalDevices(inst, &nd, nullptr); std::vector<VkPhysicalDevice> devs(nd); vkEnumeratePhysicalDevices(inst, &nd, devs.data());
    auto hasExt = [](VkPhysicalDevice d, const char* name) { uint32_t n = 0; vkEnumerateDeviceExtensionProperties(d, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> e(n); vkEnumerateDeviceExtensionProperties(d, nullptr, &n, e.data());
        for (auto& x : e) { if (!std::strcmp(x.extensionName, name)) return true; }
        return false; };
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    VkPhysicalDeviceMeshShaderFeaturesEXT meshF{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    for (auto d : devs) {
        if (!hasExt(d, VK_EXT_MESH_SHADER_EXTENSION_NAME)) continue;
        meshF.pNext = &f13; VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2}; f2.pNext = &meshF; vkGetPhysicalDeviceFeatures2(d, &f2);
        if (meshF.taskShader && meshF.meshShader && f13.dynamicRendering && f13.synchronization2) { pd = d; break; }
    }
    if (pd == VK_NULL_HANDLE) { std::printf("  no device here has task and mesh shaders (VK_EXT_mesh_shader), dynamic rendering and synchronization2\n"); return 2; }
    VkPhysicalDeviceMeshShaderPropertiesEXT meshP{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_PROPERTIES_EXT};
    VkPhysicalDeviceDriverProperties driver{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES}; driver.pNext = &meshP;
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2}; p2.pNext = &driver; vkGetPhysicalDeviceProperties2(pd, &p2);
    const VkPhysicalDeviceProperties& props = p2.properties;
    std::printf("  device: %s, Vulkan %u.%u.%u\n", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion));
    std::printf("  driver: %s, %s (driverVersion %u)\n", driver.driverName, driver.driverInfo, props.driverVersion);
    std::printf("  task workgroups a launch may have, it reports: %u x %u x %u, %u in all\n", meshP.maxTaskWorkGroupCount[0],
                meshP.maxTaskWorkGroupCount[1], meshP.maxTaskWorkGroupCount[2], meshP.maxTaskWorkGroupTotalCount);

    // ---- A device: task and mesh shaders, dynamic rendering, synchronization2, and maintenance4 if offered (LocalSizeId) ----
    VkPhysicalDeviceMeshShaderFeaturesEXT meshE{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT}; meshE.taskShader = VK_TRUE; meshE.meshShader = VK_TRUE;
    VkPhysicalDeviceVulkan13Features e13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; e13.dynamicRendering = VK_TRUE; e13.synchronization2 = VK_TRUE; e13.maintenance4 = f13.maintenance4; e13.pNext = &meshE;
    uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, nullptr); std::vector<VkQueueFamilyProperties> qf(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qf.data());
    uint32_t family = 0; while (family < nq && !(qf[family].queueFlags & VK_QUEUE_GRAPHICS_BIT)) ++family;
    if (family == nq) { std::printf("  the device has no graphics queue\n"); return 2; }
    const float prio = 1.0f; VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qci.queueFamilyIndex = family; qci.queueCount = 1; qci.pQueuePriorities = &prio;
    const char* ext[] = {VK_EXT_MESH_SHADER_EXTENSION_NAME};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.pNext = &e13; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = ext;
    VkDevice dev; CHECK_VK(vkCreateDevice(pd, &dci, nullptr, &dev)); VkQueue queue; vkGetDeviceQueue(dev, family, 0, &queue);
    const auto drawMeshTasks = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(vkGetDeviceProcAddr(dev, "vkCmdDrawMeshTasksEXT"));
    if (!drawMeshTasks) { std::printf("  vkCmdDrawMeshTasksEXT was not found\n"); return 2; }

    // ---- The bits: one host-visible, coherent storage buffer, task bits then mesh bits ----
    const VkDeviceSize bytes = 2u * kWords * 4u;
    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bci.size = bytes; bci.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer buffer; CHECK_VK(vkCreateBuffer(dev, &bci, nullptr, &buffer));
    VkMemoryRequirements req; vkGetBufferMemoryRequirements(dev, buffer, &req);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    uint32_t type = 0; while (type < mp.memoryTypeCount && !(((req.memoryTypeBits >> type) & 1u) && (mp.memoryTypes[type].propertyFlags & want) == want)) ++type;
    if (type == mp.memoryTypeCount) { std::printf("  no host-visible, coherent memory for a storage buffer\n"); return 2; }
    VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = req.size; mai.memoryTypeIndex = type;
    VkDeviceMemory memory; CHECK_VK(vkAllocateMemory(dev, &mai, nullptr, &memory)); CHECK_VK(vkBindBufferMemory(dev, buffer, memory, 0));
    void* mapped = nullptr; CHECK_VK(vkMapMemory(dev, memory, 0, VK_WHOLE_SIZE, 0, &mapped));
    const uint32_t* bits = static_cast<const uint32_t*>(mapped);

    // ---- The pipeline: task and mesh shaders, the rasterizer discarding everything, no attachments ----
    VkDescriptorSetLayoutBinding binding{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT, nullptr};
    VkDescriptorSetLayoutCreateInfo dslci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dslci.bindingCount = 1; dslci.pBindings = &binding;
    VkDescriptorSetLayout setLayout; CHECK_VK(vkCreateDescriptorSetLayout(dev, &dslci, nullptr, &setLayout));
    VkPushConstantRange push{VK_SHADER_STAGE_TASK_BIT_EXT, 0, 8};
    VkPipelineLayoutCreateInfo plci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; plci.setLayoutCount = 1; plci.pSetLayouts = &setLayout; plci.pushConstantRangeCount = 1; plci.pPushConstantRanges = &push;
    VkPipelineLayout layout; CHECK_VK(vkCreatePipelineLayout(dev, &plci, nullptr, &layout));
    VkShaderModuleCreateInfo smci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    smci.codeSize = taskCode.size() * 4; smci.pCode = taskCode.data(); VkShaderModule taskModule; CHECK_VK(vkCreateShaderModule(dev, &smci, nullptr, &taskModule));
    smci.codeSize = meshCode.size() * 4; smci.pCode = meshCode.data(); VkShaderModule meshModule; CHECK_VK(vkCreateShaderModule(dev, &smci, nullptr, &meshModule));
    VkPipelineShaderStageCreateInfo stages[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    stages[0].stage = VK_SHADER_STAGE_TASK_BIT_EXT; stages[0].module = taskModule; stages[0].pName = "main";
    stages[1].stage = VK_SHADER_STAGE_MESH_BIT_EXT; stages[1].module = meshModule; stages[1].pName = "main";
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.rasterizerDiscardEnable = VK_TRUE; raster.lineWidth = 1.0f;   // with discard on, no viewport or multisample state is read
    VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    VkGraphicsPipelineCreateInfo gpci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO}; gpci.pNext = &rendering;
    gpci.stageCount = 2; gpci.pStages = stages; gpci.pRasterizationState = &raster; gpci.layout = layout;
    VkPipeline pipeline; CHECK_VK(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gpci, nullptr, &pipeline));

    VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1};
    VkDescriptorPoolCreateInfo dpci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dpci.maxSets = 1; dpci.poolSizeCount = 1; dpci.pPoolSizes = &poolSize;
    VkDescriptorPool descriptorPool; CHECK_VK(vkCreateDescriptorPool(dev, &dpci, nullptr, &descriptorPool));
    VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; dsai.descriptorPool = descriptorPool; dsai.descriptorSetCount = 1; dsai.pSetLayouts = &setLayout;
    VkDescriptorSet set; CHECK_VK(vkAllocateDescriptorSets(dev, &dsai, &set));
    VkDescriptorBufferInfo dbi{buffer, 0, VK_WHOLE_SIZE};
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; write.dstSet = set; write.descriptorCount = 1; write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; write.pBufferInfo = &dbi;
    vkUpdateDescriptorSets(dev, 1, &write, 0, nullptr);

    VkCommandPoolCreateInfo cpci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpci.queueFamilyIndex = family;
    VkCommandPool commandPool; CHECK_VK(vkCreateCommandPool(dev, &cpci, nullptr, &commandPool));
    VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cbai.commandPool = commandPool; cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cbai.commandBufferCount = 1;
    VkCommandBuffer cb; CHECK_VK(vkAllocateCommandBuffers(dev, &cbai, &cb));
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; VkFence fence; CHECK_VK(vkCreateFence(dev, &fci, nullptr, &fence));

    // ---- Each shape: clear the bits, draw, wait, count ----
    std::printf("\n  %u task workgroups, numbered 0 to %u, in each shape (x x y x z, and how many draws):\n\n", kAll, kAll - 1);
    bool allRan = true;
    for (const Shape& s : kShapes) {
        const uint32_t perDraw = s.x * s.y * s.z, total = perDraw * s.draws;
        char name[96]; std::snprintf(name, sizeof name, "%u x %u x %u%s", s.x, s.y, s.z,
                                     s.draws > 1 ? (", " + std::to_string(s.draws) + " draws").c_str() : "");
        if (s.x > meshP.maxTaskWorkGroupCount[0] || s.y > meshP.maxTaskWorkGroupCount[1] || s.z > meshP.maxTaskWorkGroupCount[2] ||
            perDraw > meshP.maxTaskWorkGroupTotalCount) {
            std::printf("  %-24s skipped: over the limits this GPU reports\n", name);
            continue;
        }
        CHECK_VK(vkResetCommandBuffer(cb, 0));
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        CHECK_VK(vkBeginCommandBuffer(cb, &begin));
        vkCmdFillBuffer(cb, buffer, 0, VK_WHOLE_SIZE, 0u);
        VkMemoryBarrier2 cleared{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        cleared.srcStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT; cleared.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        cleared.dstStageMask = VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT | VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT;
        cleared.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; dep.memoryBarrierCount = 1; dep.pMemoryBarriers = &cleared;
        vkCmdPipelineBarrier2(cb, &dep);
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO}; ri.renderArea = {{0, 0}, {1, 1}}; ri.layerCount = 1;
        vkCmdBeginRendering(cb, &ri);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, nullptr);
        for (uint32_t k = 0; k < s.draws; ++k) {
            const uint32_t values[2] = {k * perDraw, total};
            vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_TASK_BIT_EXT, 0, 8, values);
            drawMeshTasks(cb, s.x, s.y, s.z);
        }
        vkCmdEndRendering(cb);
        VkMemoryBarrier2 written{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        written.srcStageMask = VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT | VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT; written.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        written.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; written.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        dep.pMemoryBarriers = &written; vkCmdPipelineBarrier2(cb, &dep);
        CHECK_VK(vkEndCommandBuffer(cb));
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cb;
        CHECK_VK(vkQueueSubmit(queue, 1, &si, fence));
        CHECK_VK(vkWaitForFences(dev, 1, &fence, VK_TRUE, UINT64_MAX)); CHECK_VK(vkResetFences(dev, 1, &fence));
        const uint32_t tasks = Count(bits, total), meshes = Count(bits + kMesh, total);
        const bool every = tasks == total && meshes == total;
        allRan = allRan && every;
        std::printf("  %-24s task %6u of %6u, mesh %6u of %6u: %s\n", name, tasks, total, meshes, total, every ? "all ran" : "SOME DID NOT RUN");
        if (!every) {
            std::printf("  %-24s   task workgroups that ran: %s\n", "", Runs(bits, total).c_str());
            std::printf("  %-24s   mesh workgroups that ran: %s\n", "", Runs(bits + kMesh, total).c_str());
        }
    }
    std::printf("\n  validation errors: %d\n", validationErrors);
    std::printf("  %s\n", allRan && validationErrors == 0 ? "EVERY SHAPE RAN EVERY WORKGROUP" : "SOME WORKGROUPS DID NOT RUN, OR THE LAYER REPORTED AN ERROR: please send this report");

    vkDeviceWaitIdle(dev);
    vkDestroyFence(dev, fence, nullptr); vkDestroyCommandPool(dev, commandPool, nullptr); vkDestroyDescriptorPool(dev, descriptorPool, nullptr);
    vkDestroyPipeline(dev, pipeline, nullptr); vkDestroyShaderModule(dev, taskModule, nullptr); vkDestroyShaderModule(dev, meshModule, nullptr);
    vkDestroyPipelineLayout(dev, layout, nullptr); vkDestroyDescriptorSetLayout(dev, setLayout, nullptr);
    vkUnmapMemory(dev, memory); vkDestroyBuffer(dev, buffer, nullptr); vkFreeMemory(dev, memory, nullptr);
    vkDestroyDevice(dev, nullptr);
    if (messenger) { const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst, "vkDestroyDebugUtilsMessengerEXT")); if (destroy) destroy(inst, messenger, nullptr); }
    vkDestroyInstance(inst, nullptr);
    return allRan && validationErrors == 0 ? 0 : 1;
}
