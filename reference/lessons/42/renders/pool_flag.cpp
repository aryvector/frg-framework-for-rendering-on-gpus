// Lesson 42, Step 10: does the validation layer report a set of an update-after-bind-pool layout allocated from a pool
// made without VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT (VUID-VkDescriptorSetAllocateInfo-pSetLayouts-03044)?
// Plain Vulkan, no engine: the table's layout (binding 0, 8 combined image samplers, the four binding flags, the
// UPDATE_AFTER_BIND_POOL layout flag) and a pool of 8 samplers for 1 set, made once with the pool flag and once without.
//   python pool_flag.py > pool_flag.out
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static std::vector<std::string> g_messages;
static VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                                const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
        g_messages.push_back(data->pMessageIdName ? data->pMessageIdName : "(no id)");
    return VK_FALSE;
}

int main()
{
    const char* layer = "VK_LAYER_KHRONOS_validation";
    const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkDebugUtilsMessengerCreateInfoEXT dm{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    dm.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
    dm.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
    dm.pfnUserCallback = OnMessage;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pNext = &dm;
    ici.pApplicationInfo = &app;
    ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &layer;
    ici.enabledExtensionCount = 1; ici.ppEnabledExtensionNames = &ext;
    VkInstance instance{};
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) { std::printf("no instance with the validation layer\n"); return 1; }
    // The messenger in pNext above covers only vkCreateInstance itself; this one, every call after it.
    auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    VkDebugUtilsMessengerEXT messenger{};
    if (!create || create(instance, &dm, nullptr, &messenger) != VK_SUCCESS) { std::printf("no messenger\n"); return 1; }

    uint32_t n = 0; vkEnumeratePhysicalDevices(instance, &n, nullptr);
    std::vector<VkPhysicalDevice> gpus(n); vkEnumeratePhysicalDevices(instance, &n, gpus.data());
    VkPhysicalDeviceProperties props{}; vkGetPhysicalDeviceProperties(gpus[0], &props);
    uint32_t layerVersion = 0;
    { uint32_t c = 0; vkEnumerateInstanceLayerProperties(&c, nullptr); std::vector<VkLayerProperties> l(c);
      vkEnumerateInstanceLayerProperties(&c, l.data());
      for (auto& p : l) if (!std::strcmp(p.layerName, layer)) layerVersion = p.specVersion; }
    std::printf("GPU: %s; validation layer %u.%u.%u\n", props.deviceName, VK_API_VERSION_MAJOR(layerVersion),
                VK_API_VERSION_MINOR(layerVersion), VK_API_VERSION_PATCH(layerVersion));

    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    f12.descriptorIndexing = VK_TRUE;
    f12.descriptorBindingPartiallyBound = VK_TRUE;
    f12.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
    f12.descriptorBindingUpdateUnusedWhilePending = VK_TRUE;
    f12.descriptorBindingVariableDescriptorCount = VK_TRUE;
    f12.runtimeDescriptorArray = VK_TRUE;
    const float priority = 1.0f;
    VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    q.queueFamilyIndex = 0; q.queueCount = 1; q.pQueuePriorities = &priority;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &f12; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    VkDevice device{};
    if (vkCreateDevice(gpus[0], &dci, nullptr, &device) != VK_SUCCESS) { std::printf("no device\n"); return 1; }

    const VkDescriptorBindingFlags flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
                                           VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT |
                                           VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;
    VkDescriptorSetLayoutBindingFlagsCreateInfo bf{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
    bf.bindingCount = 1; bf.pBindingFlags = &flags;
    VkDescriptorSetLayoutBinding binding{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8, VK_SHADER_STAGE_ALL, nullptr};
    VkDescriptorSetLayoutCreateInfo lci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    lci.pNext = &bf; lci.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
    lci.bindingCount = 1; lci.pBindings = &binding;
    VkDescriptorSetLayout layout{};
    vkCreateDescriptorSetLayout(device, &lci, nullptr, &layout);
    std::printf("layout made: %zu validation errors\n", g_messages.size());
    g_messages.clear();

    for (const bool withFlag : {true, false})
    {
        const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8};
        VkDescriptorPoolCreateInfo pci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pci.flags = withFlag ? VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT : 0u;
        pci.maxSets = 1; pci.poolSizeCount = 1; pci.pPoolSizes = &size;
        VkDescriptorPool pool{};
        vkCreateDescriptorPool(device, &pci, nullptr, &pool);
        const uint32_t count = 8;
        VkDescriptorSetVariableDescriptorCountAllocateInfo var{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO};
        var.descriptorSetCount = 1; var.pDescriptorCounts = &count;
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.pNext = &var; ai.descriptorPool = pool; ai.descriptorSetCount = 1; ai.pSetLayouts = &layout;
        VkDescriptorSet set{};
        const VkResult r = vkAllocateDescriptorSets(device, &ai, &set);
        std::printf("pool %s UPDATE_AFTER_BIND: vkAllocateDescriptorSets returned %d; validation errors:",
                    withFlag ? "with" : "without", static_cast<int>(r));
        if (g_messages.empty()) std::printf(" none");
        for (const auto& m : g_messages) std::printf(" %s", m.c_str());
        std::printf("\n");
        g_messages.clear();
        vkDestroyDescriptorPool(device, pool, nullptr);
    }
    vkDestroyDescriptorSetLayout(device, layout, nullptr);
    vkDestroyDevice(device, nullptr);
    reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
        instance, messenger, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
