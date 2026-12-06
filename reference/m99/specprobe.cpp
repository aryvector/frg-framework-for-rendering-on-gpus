// What a shader sees when its eight bool specialization constants are given
// VkBool32 data, and when they are given one C++ bool per feature.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
static int g_err = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { ++g_err; std::printf("    validation: %s\n", d->pMessageIdName ? d->pMessageIdName : "?"); }
    return VK_FALSE;
}
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const bool packed = argc > 1 && std::strcmp(argv[1], "packed") == 0;
    const uint32_t key = (1u << 1) | (1u << 6);      // tangents and fog
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT; mci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; mci.pfnUserCallback = cb;
    const char* layers[] = {"VK_LAYER_KHRONOS_validation"}; const char* ex[] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mci}; ici.pApplicationInfo = &ai;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = layers; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = ex;
    VkInstance inst; vkCreateInstance(&ici, nullptr, &inst);
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(inst, &n, &pd);
    float pr = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &pr;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice dev; vkCreateDevice(pd, &dci, nullptr, &dev); VkQueue queue; vkGetDeviceQueue(dev, 0, 0, &queue);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    VkBuffer buf; VkDeviceMemory mem;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = 32; bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT; vkCreateBuffer(dev, &bi, nullptr, &buf);
    VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, buf, &r); uint32_t t = 0;
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) if ((r.memoryTypeBits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & 6u) == 6u) { t = i; break; }
    VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = r.size; mai.memoryTypeIndex = t;
    vkAllocateMemory(dev, &mai, nullptr, &mem); vkBindBufferMemory(dev, buf, mem, 0);
    { void* p; vkMapMemory(dev, mem, 0, 32, 0, &p); std::memset(p, 0xEE, 32); vkUnmapMemory(dev, mem); }
    // the specialization data, both ways
    std::vector<VkSpecializationMapEntry> entries; std::vector<VkBool32> good(8); bool bad[8];
    for (uint32_t i = 0; i < 8; ++i) {
        good[i] = (key >> i) & 1u; bad[i] = ((key >> i) & 1u) != 0;
        entries.push_back({i, packed ? uint32_t(i * sizeof(bool)) : uint32_t(i * sizeof(VkBool32)), sizeof(VkBool32)});
    }
    VkSpecializationInfo si{8, entries.data(), packed ? sizeof(bad) : good.size() * sizeof(VkBool32), packed ? (const void*)bad : (const void*)good.data()};
    std::ifstream sf("readspec.spv", std::ios::binary); std::vector<char> code((std::istreambuf_iterator<char>(sf)), {});
    VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; smi.codeSize = code.size(); smi.pCode = (const uint32_t*)code.data();
    VkShaderModule sm; vkCreateShaderModule(dev, &smi, nullptr, &sm);
    VkDescriptorSetLayoutBinding lb{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 1; dl.pBindings = &lb;
    VkDescriptorSetLayout sl; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &sl);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &sl;
    VkPipelineLayout pl; vkCreatePipelineLayout(dev, &pli, nullptr, &pl);
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cpi.layout = pl;
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", &si};
    VkPipeline pipe; VkResult pr2 = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpi, nullptr, &pipe);
    std::printf("  %s: pipeline creation returned %d\n", packed ? "one bool per feature" : "VkBool32 per feature", pr2);
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}; VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dp.maxSets = 1; dp.poolSizeCount = 1; dp.pPoolSizes = &ps; VkDescriptorPool pool; vkCreateDescriptorPool(dev, &dp, nullptr, &pool);
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; sa.descriptorPool = pool; sa.descriptorSetCount = 1; sa.pSetLayouts = &sl;
    VkDescriptorSet set; vkAllocateDescriptorSets(dev, &sa, &set);
    VkDescriptorBufferInfo dbi{buf, 0, 32}; VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; w.dstSet = set; w.descriptorCount = 1;
    w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &dbi; vkUpdateDescriptorSets(dev, 1, &w, 0, nullptr);
    VkCommandPoolCreateInfo cpc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; vkCreateCommandPool(dev, &cpc, nullptr, &cp);
    VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool = cp; ca.commandBufferCount = 1;
    VkCommandBuffer cmd; vkAllocateCommandBuffers(dev, &ca, &cmd); VkCommandBufferBeginInfo bg{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cmd, &bg); vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &set, 0, nullptr); vkCmdDispatch(cmd, 1, 1, 1); vkEndCommandBuffer(cmd);
    VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO}; sub.commandBufferCount = 1; sub.pCommandBuffers = &cmd; vkQueueSubmit(queue, 1, &sub, VK_NULL_HANDLE); vkQueueWaitIdle(queue);
    uint32_t* v; vkMapMemory(dev, mem, 0, 32, 0, (void**)&v);
    std::printf("  the shader saw:");
    const char* names[] = {"normal map", "tangents", "alpha test", "alpha blend", "shadows", "soft shadows", "fog", "height fog"};
    for (int i = 0; i < 8; ++i) std::printf(" %s=%u%s", names[i], v[i], (v[i] != ((key >> i) & 1u)) ? "(WRONG)" : "");
    std::printf("\n  validation errors: %d\n", g_err);
    return 0;
}
