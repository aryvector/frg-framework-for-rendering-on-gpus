// Lesson 17's interface measurement: what happens when two stages, or a shader and its pipeline layout, disagree.
// Each case creates one graphics pipeline with the validation layer on and prints the result of
// vkCreateGraphicsPipelines and every validation message, as its VUID and the part of its text that says what is wrong
// (the handles and the quoted specification sentence are left out: the handles change from run to run).
// The messenger returns VK_FALSE, so the layer reports and the call goes on to the driver; with "stop" it returns
// VK_TRUE, as the tests' messenger (frg/tests/GpuDevice.hpp, StopReportedCalls) does, and the layer stops the call.
//   iface SPV_DIR [stop]      SPV_DIR holds the .spv files make.py compiled from the shaders beside this file
#include <vulkan/vulkan.h>

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace
{
int g_messages = 0;
bool g_stop = false;           // "stop": the messenger returns VK_TRUE

void PrintWrapped(const std::string& text)
{
    std::string line;
    size_t at = 0;
    while (at < text.size())
    {
        size_t end = text.find(' ', at);
        if (end == std::string::npos) end = text.size();
        const std::string word = text.substr(at, end - at);
        if (!line.empty() && line.size() + 1 + word.size() > 80)
        {
            std::printf("      %s\n", line.c_str());
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        at = end + 1;
    }
    if (!line.empty()) std::printf("      %s\n", line.c_str());
}

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity < VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) return VK_FALSE;
    ++g_messages;
    // Layer 1.4.357 breaks its messages into lines and puts the specification's sentence on a line of its own: the
    // line breaks become spaces, runs of spaces one space, and the text is cut where the quoted sentence starts.
    std::string text;
    for (const char c : std::string(data->pMessage))
    {
        const char d = (c == '\n' || c == '\r' || c == '\t') ? ' ' : c;
        if (d == ' ' && (text.empty() || text.back() == ' ')) continue;
        text += d;
    }
    const size_t call = text.find("vkCreateGraphicsPipelines(): ");
    if (call != std::string::npos) text = text.substr(call + 29);
    const size_t spec = text.find("The Vulkan spec states:");
    if (spec != std::string::npos) text = text.substr(0, spec);
    while (!text.empty() && text.back() == ' ') text.pop_back();
    std::printf("    %s\n", data->pMessageIdName ? data->pMessageIdName : "(no id)");
    if (!g_stop) PrintWrapped(text);         // the text is printed in the first run only
    return g_stop ? VK_TRUE : VK_FALSE;
}

std::vector<uint32_t> ReadWords(const std::string& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    const size_t bytes = static_cast<size_t>(file.tellg());
    std::vector<uint32_t> words(bytes / 4);
    file.seekg(0);
    file.read(reinterpret_cast<char*>(words.data()), static_cast<std::streamsize>(bytes));
    return words;
}

VkShaderModule Module(VkDevice device, const std::string& path)
{
    const std::vector<uint32_t> words = ReadWords(path);
    VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    info.codeSize = words.size() * 4u;
    info.pCode = words.data();
    VkShaderModule module = VK_NULL_HANDLE;
    vkCreateShaderModule(device, &info, nullptr, &module);
    return module;
}

void Pipeline(VkDevice device, const std::string& dir, const char* title, const char* vert, const char* frag,
              VkPipelineLayout layout)
{
    std::printf("%s\n", title);
    g_messages = 0;
    const VkShaderModule v = Module(device, dir + "/" + vert), f = Module(device, dir + "/" + frag);
    VkPipelineShaderStageCreateInfo stages[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
                                                 {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;   stages[0].module = v; stages[0].pName = "main";
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = f; stages[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    const VkViewport viewport{0.0f, 0.0f, 4.0f, 4.0f, 0.0f, 1.0f};
    const VkRect2D scissor{{0, 0}, {4u, 4u}};
    VkPipelineViewportStateCreateInfo viewports{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewports.viewportCount = 1u; viewports.pViewports = &viewport; viewports.scissorCount = 1u; viewports.pScissors = &scissor;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState attachment{};
    attachment.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1u; blend.pAttachments = &attachment;
    const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    rendering.colorAttachmentCount = 1u; rendering.pColorAttachmentFormats = &format;
    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.pNext = &rendering; info.stageCount = 2u; info.pStages = stages; info.pVertexInputState = &vertexInput;
    info.pInputAssemblyState = &assembly; info.pViewportState = &viewports; info.pRasterizationState = &raster;
    info.pMultisampleState = &multisample; info.pColorBlendState = &blend; info.layout = layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1u, &info, nullptr, &pipeline);
    if (g_messages == 0) std::printf("    no validation message\n");
    std::printf("    vkCreateGraphicsPipelines: %s%s\n",
                result == VK_SUCCESS ? "VK_SUCCESS" : result == VK_ERROR_VALIDATION_FAILED_EXT ? "VK_ERROR_VALIDATION_FAILED" : "another error",
                pipeline == VK_NULL_HANDLE ? ", and no pipeline" : "");
    if (pipeline != VK_NULL_HANDLE) vkDestroyPipeline(device, pipeline, nullptr);
    vkDestroyShaderModule(device, v, nullptr);
    vkDestroyShaderModule(device, f, nullptr);
}

VkDevice MakeDevice(VkPhysicalDevice gpu, bool maintenance4)
{
    const float priority = 1.0f;
    VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    queue.queueCount = 1u; queue.pQueuePriorities = &priority;
    VkPhysicalDeviceVulkan13Features features13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    features13.dynamicRendering = VK_TRUE;
    features13.maintenance4 = maintenance4 ? VK_TRUE : VK_FALSE;
    VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    info.pNext = &features13; info.queueCreateInfoCount = 1u; info.pQueueCreateInfos = &queue;
    VkDevice device = VK_NULL_HANDLE;
    vkCreateDevice(gpu, &info, nullptr, &device);
    return device;
}
} // namespace

int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    const std::string dir = argv[1];
    g_stop = argc > 2 && std::string(argv[2]) == "stop";
    const char* layers[] = {"VK_LAYER_KHRONOS_validation"};
    const char* extensions[] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkDebugUtilsMessengerCreateInfoEXT messenger{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    messenger.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    messenger.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    messenger.pfnUserCallback = OnMessage;
    VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instanceInfo.pApplicationInfo = &app;
    instanceInfo.enabledLayerCount = 1u; instanceInfo.ppEnabledLayerNames = layers;
    instanceInfo.enabledExtensionCount = 1u; instanceInfo.ppEnabledExtensionNames = extensions;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&instanceInfo, nullptr, &instance) != VK_SUCCESS) { std::printf("no instance\n"); return 1; }
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
    const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
    VkDebugUtilsMessengerEXT listener = VK_NULL_HANDLE;
    create(instance, &messenger, nullptr, &listener);   // with a messenger of its own, the layer prints nothing itself
    uint32_t count = 1u;
    VkPhysicalDevice gpu = VK_NULL_HANDLE;
    vkEnumeratePhysicalDevices(instance, &count, &gpu);
    // What this run used, so a page quoting it can say which layer and which GPU said what follows.
    uint32_t layerCount = 0u;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> found(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, found.data());
    for (const VkLayerProperties& l : found)
        if (std::string(l.layerName) == layers[0])
            std::printf("the layer: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    VkPhysicalDeviceProperties gpuProperties{};
    vkGetPhysicalDeviceProperties(gpu, &gpuProperties);
    std::printf("the GPU: %s, Vulkan %u.%u.%u\n", gpuProperties.deviceName, VK_API_VERSION_MAJOR(gpuProperties.apiVersion),
                VK_API_VERSION_MINOR(gpuProperties.apiVersion), VK_API_VERSION_PATCH(gpuProperties.apiVersion));

    VkDevice device = MakeDevice(gpu, false);
    VkPipelineLayoutCreateInfo emptyInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout empty = VK_NULL_HANDLE;
    vkCreatePipelineLayout(device, &emptyInfo, nullptr, &empty);

    std::printf("== two stages (maintenance4 not enabled)\n");
    Pipeline(device, dir, "vec3 written at 0, vec3 read; vec4 written at 2, not read", "v3.vert.spv", "in3.frag.spv", empty);
    Pipeline(device, dir, "vec3 written at 0, vec4 read", "v3.vert.spv", "in4.frag.spv", empty);
    Pipeline(device, dir, "vec3 written at 0, vec3 read; nothing written at 1, vec4 read", "v3.vert.spv", "in3and4.frag.spv", empty);
    Pipeline(device, dir, "vec4 written at 0, vec3 read", "v4.vert.spv", "in3.frag.spv", empty);

    std::printf("== a shader and its layout\n");
    VkDescriptorSetLayoutBinding binding{};
    binding.binding = 0u; binding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; binding.descriptorCount = 1u;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo setInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    setInfo.bindingCount = 1u; setInfo.pBindings = &binding;
    VkDescriptorSetLayout set = VK_NULL_HANDLE;
    vkCreateDescriptorSetLayout(device, &setInfo, nullptr, &set);
    const VkPushConstantRange range{VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u};
    VkPipelineLayoutCreateInfo wrongInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    wrongInfo.setLayoutCount = 1u; wrongInfo.pSetLayouts = &set;
    wrongInfo.pushConstantRangeCount = 1u; wrongInfo.pPushConstantRanges = &range;
    VkPipelineLayout wrong = VK_NULL_HANDLE;
    vkCreatePipelineLayout(device, &wrongInfo, nullptr, &wrong);
    Pipeline(device, dir, "a uniform buffer read at set 0, binding 0; the layout has a storage buffer there", "v4.vert.spv",
             "resources.frag.spv", wrong);
    vkDestroyPipelineLayout(device, wrong, nullptr);
    vkDestroyDescriptorSetLayout(device, set, nullptr);
    vkDestroyPipelineLayout(device, empty, nullptr);
    vkDestroyDevice(device, nullptr);

    device = MakeDevice(gpu, true);
    vkCreatePipelineLayout(device, &emptyInfo, nullptr, &empty);
    std::printf("== two stages, maintenance4 enabled\n");
    Pipeline(device, dir, "vec4 written at 0, vec3 read", "v4.vert.spv", "in3.frag.spv", empty);
    vkDestroyPipelineLayout(device, empty, nullptr);
    vkDestroyDevice(device, nullptr);
    destroy(instance, listener, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
