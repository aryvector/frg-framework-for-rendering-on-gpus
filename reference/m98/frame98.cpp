// Executes Lesson 98's frame on the GPU exactly as the engine plans it: every
// target an image, every memory slot one VkDeviceMemory, images that share a
// slot bound to the same memory. --bug plans with outputs dying at their last
// write. Writes the scene output to <out>.raw (RGBA8, 128 x 128).
#include <FrameGraph/FramePlan.hpp>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
using namespace FRG::FrameGraph;
static int g_err = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL cb(VkDebugUtilsMessageSeverityFlagBitsEXT s, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) { ++g_err; std::printf("    validation: %s\n", d->pMessageIdName ? d->pMessageIdName : "?"); }
    return VK_FALSE;
}
static std::vector<char> rd(const char* f) { std::ifstream s(f, std::ios::binary); return {std::istreambuf_iterator<char>(s), {}}; }
int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const bool bug = argc > 2 && std::strcmp(argv[2], "--bug") == 0;
    const char* out = argc > 1 ? argv[1] : "scene";
    // ---- the frame, and its plan, from the engine -----------------------------
    auto P = [](const char* n, std::vector<ResourceUse> u) { return PassDescription{n, std::move(u)}; };
    auto R = [](uint32_t r) { return ResourceUse{r, Access::Read}; };
    auto W = [](uint32_t r) { return ResourceUse{r, Access::Write}; };
    const std::vector<PassDescription> passes{P("gradient", {W(0)}), P("mask", {W(1)}), P("debug", {R(0), W(2)}),
                                              P("combine", {R(0), R(1), W(3)}), P("legend", {R(0), R(1), W(4)})};
    const char* shader[] = {"gradient.spv", "mask.spv", "debug.spv", "combine.spv", "legend.spv"};
    const std::vector<uint32_t> outputs{3, 4};
    const uint32_t N = 128;
    const VkDeviceSize bytes = N * N * 4;
    FramePlan plan = PlanFrame(passes, outputs, {}, {}, std::vector<VkDeviceSize>(5, bytes));
    if (bug) {   // the mistake: an output's life ends at its last write
        std::vector<TargetLifetime> compact; std::vector<uint32_t> which;
        const auto life = ResourceLifetimes(passes, plan.order);
        for (uint32_t r = 0; r < 5; ++r) if (plan.used[r]) {
            plan.lifetimes[r].lastPass = life[r]->last;
            compact.push_back(plan.lifetimes[r]); which.push_back(r);
        }
        const AliasPlan a = PlanAliases(compact);
        for (size_t k = 0; k < which.size(); ++k) plan.slotOf[which[k]] = a.slotOf[k];
        plan.slotBytes = a.slotBytes;
    }
    std::printf("  plan: order");
    for (uint32_t p : plan.order) std::printf(" %s", passes[p].name.c_str());
    std::printf("; slots:");
    for (uint32_t r = 0; r < 5; ++r) std::printf(" %u->%s", r, plan.used[r] ? std::to_string(plan.slotOf[r]).c_str() : "unused");
    const auto problems = ValidateFrame(passes, plan, outputs, {});
    std::printf("; ValidateFrame: %zu problem(s)%s\n", problems.size(), problems.empty() ? "" : (" — " + problems[0]).c_str());
    // ---- Vulkan -----------------------------------------------------------------
    VkValidationFeatureEnableEXT en[] = {VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT};
    VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT}; vf.enabledValidationFeatureCount = 1; vf.pEnabledValidationFeatures = en;
    VkDebugUtilsMessengerCreateInfoEXT mci{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT, &vf};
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
    auto memType = [&](uint32_t bits, VkMemoryPropertyFlags want) { for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i; return 0u; };
    // one image per used target; one allocation per slot; shared slots, shared memory
    VkImage img[5]{}; VkImageView view[5]{};
    std::vector<VkDeviceMemory> slotMem(plan.slotBytes.size(), VK_NULL_HANDLE);
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {N, N, 1}; ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    for (uint32_t r = 0; r < 5; ++r) if (plan.used[r]) vkCreateImage(dev, &ii, nullptr, &img[r]);
    for (uint32_t s = 0; s < slotMem.size(); ++s) {
        VkMemoryRequirements req{}; uint32_t bits = ~0u; VkDeviceSize size = 0;
        for (uint32_t r = 0; r < 5; ++r) if (plan.used[r] && plan.slotOf[r] == s) {
            vkGetImageMemoryRequirements(dev, img[r], &req); bits &= req.memoryTypeBits; size = std::max(size, req.size); }
        VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; mai.allocationSize = size; mai.memoryTypeIndex = memType(bits, 0);
        vkAllocateMemory(dev, &mai, nullptr, &slotMem[s]);
    }
    for (uint32_t r = 0; r < 5; ++r) if (plan.used[r]) {
        vkBindImageMemory(dev, img[r], slotMem[plan.slotOf[r]], 0);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = img[r]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = ii.format; vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}; vkCreateImageView(dev, &vi, nullptr, &view[r]);
    }
    VkDescriptorSetLayoutBinding lb[5]; for (uint32_t i = 0; i < 5; ++i) lb[i] = {i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 5; dl.pBindings = lb;
    VkDescriptorSetLayout setLayout; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &setLayout);
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 5}; VkDescriptorPoolCreateInfo pci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pci.maxSets = 1; pci.poolSizeCount = 1; pci.pPoolSizes = &ps; VkDescriptorPool pool; vkCreateDescriptorPool(dev, &pci, nullptr, &pool);
    VkDescriptorSetAllocateInfo sai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; sai.descriptorPool = pool; sai.descriptorSetCount = 1; sai.pSetLayouts = &setLayout;
    VkDescriptorSet set; vkAllocateDescriptorSets(dev, &sai, &set);
    std::vector<VkDescriptorImageInfo> dii; std::vector<VkWriteDescriptorSet> w; dii.reserve(5);
    for (uint32_t r = 0; r < 5; ++r) if (plan.used[r]) {
        dii.push_back({VK_NULL_HANDLE, view[r], VK_IMAGE_LAYOUT_GENERAL});
        VkWriteDescriptorSet x{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; x.dstSet = set; x.dstBinding = r; x.descriptorCount = 1;
        x.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; x.pImageInfo = &dii.back(); w.push_back(x); }
    vkUpdateDescriptorSets(dev, uint32_t(w.size()), w.data(), 0, nullptr);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pli.setLayoutCount = 1; pli.pSetLayouts = &setLayout;
    VkPipelineLayout pl; vkCreatePipelineLayout(dev, &pli, nullptr, &pl);
    VkPipeline pipe[5]{};
    for (uint32_t p : plan.order) {
        auto c = rd(shader[p]); VkShaderModuleCreateInfo m{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; m.codeSize = c.size(); m.pCode = (const uint32_t*)c.data();
        VkShaderModule sm; vkCreateShaderModule(dev, &m, nullptr, &sm);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO}; cpi.layout = pl;
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, sm, "main", nullptr};
        vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cpi, nullptr, &pipe[p]);
    }
    VkBuffer rb; VkDeviceMemory rbm;
    { VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = bytes; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; vkCreateBuffer(dev, &bi, nullptr, &rb);
      VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, rb, &r); VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
      mai.allocationSize = r.size; mai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
      vkAllocateMemory(dev, &mai, nullptr, &rbm); vkBindBufferMemory(dev, rb, rbm, 0); }
    VkCommandPoolCreateInfo cpci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; VkCommandPool cp; vkCreateCommandPool(dev, &cpci, nullptr, &cp);
    VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; cbi.commandPool = cp; cbi.commandBufferCount = 1;
    VkCommandBuffer cmd; vkAllocateCommandBuffers(dev, &cbi, &cmd);
    VkCommandBufferBeginInfo bgi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; vkBeginCommandBuffer(cmd, &bgi);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &set, 0, nullptr);
    for (uint32_t pos = 0; pos < plan.order.size(); ++pos) {
        const uint32_t p = plan.order[pos];
        // a target's first use: its memory may hold another target's pixels, so its contents are discarded
        for (const auto& u : passes[p].uses) if (plan.lifetimes[u.resource].firstPass == pos) {
            VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}; b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            b.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
            b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img[u.resource]; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
        }
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipe[p]);
        vkCmdDispatch(cmd, N / 8, N / 8, 1);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER}; mb.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        mb.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    }
    { VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}; b.oldLayout = VK_IMAGE_LAYOUT_GENERAL; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
      b.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      b.image = img[3]; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
      VkBufferImageCopy region{}; region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; region.imageExtent = {N, N, 1};
      vkCmdCopyImageToBuffer(cmd, img[3], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &region); }
    vkEndCommandBuffer(cmd);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cmd;
    vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE); vkQueueWaitIdle(queue);
    void* p; vkMapMemory(dev, rbm, 0, bytes, 0, &p);
    std::ofstream(std::string(out) + ".raw", std::ios::binary).write((const char*)p, bytes);
    std::printf("  memory: %zu slot(s), %llu bytes; validation errors: %d\n", plan.slotBytes.size(),
                (unsigned long long)(plan.slotBytes.size() * bytes), g_err);
    return 0;
}
