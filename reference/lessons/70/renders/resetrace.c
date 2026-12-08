// Lesson 70, Step 15: what the validation layer says of an event set again after a reset, when nothing it follows
// orders the two. Two command buffers on one queue, each: set, wait, reset (App B's compute leg without its dispatches,
// and with a barrier of no access for the event's), submitted one after the other with no semaphore between them. That is what the compute queue sees of two compute legs
// on a GPU with two families: the semaphores between the legs are signalled on the other queue, and the layer counts a
// semaphore for an event only when it is signalled and waited on the same queue.
// resetrace.exe: as App B's leg was. resetrace.exe barrier: with the barrier after the reset, ALL_COMMANDS to COMPUTE_SHADER.
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <string.h>
static int errors = 0;
static PFN_vkDestroyDebugUtilsMessengerEXT vkDestroyDebugUtilsMessengerEXT_;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT t,
    const VkDebugUtilsMessengerCallbackDataEXT* d, void* u) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { errors++; printf("  layer: %s\n", d->pMessage); }
    return VK_FALSE; }
int main(int argc, char** argv) {
    int barrier = argc > 1 && strcmp(argv[1], "barrier") == 0;
    const char* layer = "VK_LAYER_KHRONOS_validation"; const char* ext = "VK_EXT_debug_utils";
    VkValidationFeatureEnableEXT en = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    VkValidationFeaturesEXT vf = {VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT}; vf.enabledValidationFeatureCount = 1; vf.pEnabledValidationFeatures = &en;
    VkDebugUtilsMessengerCreateInfoEXT mi = {VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT; mi.pfnUserCallback = cb;
    VkApplicationInfo ai = {VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pNext = &vf; ici.pApplicationInfo = &ai;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer; ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &ext;
    VkInstance in; if (vkCreateInstance(&ici, 0, &in)) return 1;
    PFN_vkCreateDebugUtilsMessengerEXT create = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(in, "vkCreateDebugUtilsMessengerEXT");
    vkDestroyDebugUtilsMessengerEXT_ = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(in, "vkDestroyDebugUtilsMessengerEXT");
    VkDebugUtilsMessengerEXT messenger; if (create(in, &mi, 0, &messenger)) return 3;
    uint32_t n = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(in, &n, &pd);
    float pr = 1; VkDeviceQueueCreateInfo q = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &pr;
    VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; f13.synchronization2 = VK_TRUE;
    VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.pNext = &f13; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice d; if (vkCreateDevice(pd, &dci, 0, &d)) return 2;
    VkQueue queue; vkGetDeviceQueue(d, 0, 0, &queue);
    VkEventCreateInfo eci = {VK_STRUCTURE_TYPE_EVENT_CREATE_INFO}; VkEvent ev; vkCreateEvent(d, &eci, 0, &ev);
    VkCommandPoolCreateInfo pci = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool pool; vkCreateCommandPool(d, &pci, 0, &pool);
    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cai.commandPool = pool; cai.commandBufferCount = 2;
    VkCommandBuffer cbs[2]; vkAllocateCommandBuffers(d, &cai, cbs);
    VkMemoryBarrier2 mb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; mb.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    VkDependencyInfo dep = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; dep.memoryBarrierCount = 1; dep.pMemoryBarriers = &mb;
    VkMemoryBarrier2 eb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    eb.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; eb.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    VkDependencyInfo edep = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO}; edep.memoryBarrierCount = 1; edep.pMemoryBarriers = &eb;
    VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    for (int i = 0; i < 2; i++) {
        vkBeginCommandBuffer(cbs[i], &bi);
        vkCmdSetEvent2(cbs[i], ev, &dep);
        vkCmdWaitEvents2(cbs[i], 1, &ev, &dep);
        vkCmdResetEvent2(cbs[i], ev, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
        if (barrier) vkCmdPipelineBarrier2(cbs[i], &edep);
        vkEndCommandBuffer(cbs[i]);
    }
    for (int i = 0; i < 2; i++) {
        VkCommandBufferSubmitInfo cs = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; cs.commandBuffer = cbs[i];
        VkSubmitInfo2 si = {VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cs;
        vkQueueSubmit2(queue, 1, &si, VK_NULL_HANDLE);
    }
    vkQueueWaitIdle(queue);
    vkDestroyCommandPool(d, pool, 0); vkDestroyEvent(d, ev, 0); vkDestroyDevice(d, 0);
    vkDestroyDebugUtilsMessengerEXT_(in, messenger, 0); vkDestroyInstance(in, 0);
    printf("%s: %d error(s)\n", barrier ? "with the barrier after the reset" : "without it", errors);
    return 0;
}
