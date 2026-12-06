/**
 * @file    Test100DynamicState.cpp
 * @brief   Lesson 100. What the device supports, the front face of a mirrored object, the record of what a command
 *          buffer has set, and one pipeline drawing as each draw's state says.
 */
#include "GpuKit.hpp"
#include "Test100Spirv.hpp"
#include "TestSupport.hpp"
#include <Pipelines/DynamicState.hpp>
#include <Resources/Image.hpp>

#include <array>
#include <cstring>
#include <functional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Pipelines;

TEST_SUITE("L100")
{

namespace
{
bool Says(const std::vector<std::string>& problems, const char* text)
{
    for (const std::string& p : problems)
        if (p.find(text) != std::string::npos) return true;
    return false;
}

std::array<float, 16> Scale(float x, float y, float z)   // column-major, with a translation that must not matter
{
    return {x, 0.0f, 0.0f, 0.0f, 0.0f, y, 0.0f, 0.0f, 0.0f, 0.0f, z, 0.0f, 5.0f, -3.0f, 2.0f, 1.0f};
}

VkShaderModule Module(VkDevice d, std::span<const uint32_t> words)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = words.size() * 4u;
    ci.pCode = words.data();
    VkShaderModule m = VK_NULL_HANDLE;
    REQUIRE(vkCreateShaderModule(d, &ci, nullptr, &m) == VK_SUCCESS);
    return m;
}

struct Push
{
    float offset[2];
    float mirror;
    float depth;
    uint32_t id;
};

/// One pipeline with the viewport, the scissor and DrawStateDynamics() dynamic, into a 64 x 64 colour and D32 target;
/// @p draw records the draws inside the rendering, with `push` to place each; returns the pixels of each id 0 to 3.
/// Given @p stencilFormat (a format with stencil), the target has stencil too, cleared to 0, and StencilStateDynamics()
/// are dynamic as well.
std::vector<uint32_t> DrawAndCount(FRG::Test::Kit& kit, const std::function<void(VkCommandBuffer, const std::function<void(const Push&)>&)>& draw,
                                   VkFormat stencilFormat = VK_FORMAT_UNDEFINED)
{
    const VkDevice d = kit.gpu.device.Handle();
    const bool stencil = stencilFormat != VK_FORMAT_UNDEFINED;
    const VkFormat formats[2] = {VK_FORMAT_R8G8B8A8_UNORM, stencil ? stencilFormat : VK_FORMAT_D32_SFLOAT};
    const VkImageAspectFlags depthAspect = stencil ? VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                                                   : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT);
    const VkImageLayout depthLayout = stencil ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    VkImage images[2]{};
    VkDeviceMemory memory[2]{};
    VkImageView views[2]{};
    for (int k = 0; k < 2; ++k)
    {
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = formats[k];
        ii.extent = {64u, 64u, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = k == 0 ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT : VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        REQUIRE(vkCreateImage(d, &ii, nullptr, &images[k]) == VK_SUCCESS);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(d, images[k], &r);
        uint32_t type = 0u;
        while (!((r.memoryTypeBits >> type) & 1u)) ++type;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = type;
        REQUIRE(vkAllocateMemory(d, &ai, nullptr, &memory[k]) == VK_SUCCESS);
        REQUIRE(vkBindImageMemory(d, images[k], memory[k], 0u) == VK_SUCCESS);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = images[k];
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = formats[k];
        vi.subresourceRange = {k == 0 ? VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT) : depthAspect, 0u, 1u, 0u, 1u};
        REQUIRE(vkCreateImageView(d, &vi, nullptr, &views[k]) == VK_SUCCESS);
    }
    const VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push)};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.pushConstantRangeCount = 1u;
    pli.pPushConstantRanges = &range;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    REQUIRE(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS);
    const VkShaderModule vs = Module(d, test100::k_tri_vert), fs = Module(d, test100::k_id_frag);
    const VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = vps.scissorCount = 1u;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1u;
    cb.pAttachments = &cba;
    std::vector<VkDynamicState> dynamic{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    for (const VkDynamicState s : DrawStateDynamics()) dynamic.push_back(s);
    if (stencil)
        for (const VkDynamicState s : StencilStateDynamics()) dynamic.push_back(s);
    VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dyn.dynamicStateCount = uint32_t(dynamic.size());
    dyn.pDynamicStates = dynamic.data();
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &formats[0];
    ri.depthAttachmentFormat = formats[1];
    ri.stencilAttachmentFormat = stencil ? formats[1] : VK_FORMAT_UNDEFINED;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = 2u;
    gp.pStages = stages;
    gp.pVertexInputState = &vin;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pDepthStencilState = &ds;
    gp.pColorBlendState = &cb;
    gp.pDynamicState = &dyn;
    gp.layout = layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult made = vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
    vkDestroyShaderModule(d, vs, nullptr);
    vkDestroyShaderModule(d, fs, nullptr);
    REQUIRE(made == VK_SUCCESS);
    Buffer pixels = FRG::Test::MakeBuffer(kit, 64u * 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    FRG::Test::Run(kit, [&](VkCommandBuffer cmd) {
        TransitionImage(cmd, images[0], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        TransitionImage(cmd, images[1], depthAspect, VK_IMAGE_LAYOUT_UNDEFINED, depthLayout);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = views[0];
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        da.imageView = views[1];
        da.imageLayout = depthLayout;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        da.clearValue.depthStencil = {1.0f, 0u};
        VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
        info.renderArea = {{0, 0}, {64u, 64u}};
        info.layerCount = 1u;
        info.colorAttachmentCount = 1u;
        info.pColorAttachments = &ca;
        info.pDepthAttachment = &da;
        info.pStencilAttachment = stencil ? &da : nullptr;
        vkCmdBeginRendering(cmd, &info);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        const VkViewport vp{0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {64u, 64u}};
        vkCmdSetViewport(cmd, 0u, 1u, &vp);
        vkCmdSetScissor(cmd, 0u, 1u, &sc);
        draw(cmd, [&](const Push& p) {
            vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof p, &p);
            vkCmdDraw(cmd, 3u, 1u, 0u, 0u);
        });
        vkCmdEndRendering(cmd);
        TransitionImage(cmd, images[0], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {64u, 64u, 1u};
        vkCmdCopyImageToBuffer(cmd, images[0], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, pixels.Handle(), 1u, &region);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
    });
    std::vector<uint32_t> byId(4u, 0u);
    const auto* texels = static_cast<const uint8_t*>(pixels.MappedData());
    for (uint32_t t = 0; t < 64u * 64u; ++t)
        if (texels[4u * t] >= 1u && texels[4u * t] <= 4u) ++byId[texels[4u * t] - 1u];
    vkDestroyPipeline(d, pipeline, nullptr);
    vkDestroyPipelineLayout(d, layout, nullptr);
    for (int k = 0; k < 2; ++k)
    {
        vkDestroyImageView(d, views[k], nullptr);
        vkDestroyImage(d, images[k], nullptr);
        vkFreeMemory(d, memory[k], nullptr);
    }
    return byId;
}
} // namespace

FRG_TEST("The support is what Vulkan reports for it",
         "Lesson 100 measured the course's GPU at Vulkan 1.4, so the states of extended dynamic state 1 and 2 are core, "
         "with VK_EXT_extended_dynamic_state3, its polygon mode, and any topology allowed.",
         "The version from the properties; the extension asked for by name; its feature and property structures in the "
         "pNext of vkGetPhysicalDeviceFeatures2 and vkGetPhysicalDeviceProperties2, only with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(p, &props);
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME) == 0;
        const DynamicStateSupport s = QueryDynamicState(p);
        CHECK(s.core13 == (props.apiVersion >= VK_API_VERSION_1_3));
        CHECK(s.extension3 == has);
        if (has)
        {
            VkPhysicalDeviceExtendedDynamicState3FeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
            vkGetPhysicalDeviceFeatures2(p, &f2);
            VkPhysicalDeviceExtendedDynamicState3PropertiesEXT q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_PROPERTIES_EXT};
            VkPhysicalDeviceProperties2 q2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &q};
            vkGetPhysicalDeviceProperties2(p, &q2);
            CHECK(s.polygonMode == (f.extendedDynamicState3PolygonMode == VK_TRUE));
            CHECK(s.topologyUnrestricted == (q.dynamicPrimitiveTopologyUnrestricted == VK_TRUE));
        }
        else
            CHECK_FALSE((s.polygonMode || s.topologyUnrestricted));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A transform mirrors when the determinant of its upper 3 x 3 is negative",
         "Lesson 08 showed a cube whose x was negated turning every front into a back; with two axes negated it is a "
         "rotation, with three a mirror again, as the determinant says; a translation changes nothing.",
         "The 3 x 3 determinant of the column-major matrix, expanded along its first row (m[0], m[4], m[8]); below 0 "
         "mirrors.")
{
    CHECK_FALSE(Mirrors(Scale(1.0f, 1.0f, 1.0f)));
    CHECK(Mirrors(Scale(-1.0f, 1.0f, 1.0f)));
    CHECK(Mirrors(Scale(1.0f, 2.0f, -0.5f)));
    CHECK_FALSE(Mirrors(Scale(-1.0f, -1.0f, 1.0f)));
    CHECK(Mirrors(Scale(-1.0f, -1.0f, -1.0f)));
    CHECK_FALSE(Mirrors(Scale(1.0f, 1.0f, 0.0f)));   // flattened: a determinant of 0, no mirror
    const std::array<float, 16> rotate{0.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    CHECK_FALSE(Mirrors(rotate));   // 90 degrees about z
    const std::array<float, 16> swap{0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    CHECK(Mirrors(swap));           // x and y exchanged: a mirror across x = y
}

FRG_TEST("A mirrored object's front face is turned round",
         "Lesson 100 measured triangle A culled and B drawn with front CCW; mirrored, the same culling needed front CW.",
         "Unmirrored: the model's front face. Mirrored: the other one.")
{
    CHECK(FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, false) == VK_FRONT_FACE_COUNTER_CLOCKWISE);
    CHECK(FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, true) == VK_FRONT_FACE_CLOCKWISE);
    CHECK(FrontFaceFor(VK_FRONT_FACE_CLOCKWISE, true) == VK_FRONT_FACE_COUNTER_CLOCKWISE);
    CHECK(FrontFaceFor(VK_FRONT_FACE_CLOCKWISE, false) == VK_FRONT_FACE_CLOCKWISE);
}

FRG_TEST("A dynamic state with no value is reported with its VUID; set before or after the bind, it is not",
         "Lesson 100 measured the layer (1.4.357) reporting 07840 for a draw with neither state set, 07841 once the cull "
         "mode culls, 07831, 07832, 07842 and 07843 for the others, 07844 and 07845 with the depth test on, nothing for "
         "values set before the pipeline was bound, and 07840 again in the next command buffer.",
         "Every dynamic state of the bound pipeline needs a valid value; a set before the bind stays valid when the new "
         "pipeline leaves the state dynamic.")
{
    const std::array<VkDynamicState, 2> two{VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE};
    DynamicStateTracker none;
    CHECK(Says(none.CheckDraw(), "no pipeline"));
    DynamicStateTracker t;
    t.BindPipeline(two);
    const std::vector<std::string> both = t.CheckDraw();
    CHECK(both.size() == 2u);
    CHECK(Says(both, "VK_DYNAMIC_STATE_CULL_MODE"));
    CHECK(Says(both, "VK_DYNAMIC_STATE_FRONT_FACE"));
    CHECK(Says(both, "07840"));
    CHECK(Says(both, "07841"));
    t.Set(VK_DYNAMIC_STATE_CULL_MODE);
    CHECK(t.CheckDraw().size() == 1u);
    t.Set(VK_DYNAMIC_STATE_FRONT_FACE);
    CHECK(t.CheckDraw().empty());
    DynamicStateTracker before;
    before.Set(VK_DYNAMIC_STATE_CULL_MODE);
    before.Set(VK_DYNAMIC_STATE_FRONT_FACE);
    before.BindPipeline(two);
    CHECK(before.CheckDraw().empty());
    const std::array<VkDynamicState, 6> sixStates{VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,
                                                  VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY, VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE,
                                                  VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE, VK_DYNAMIC_STATE_DEPTH_COMPARE_OP};
    DynamicStateTracker six;
    six.BindPipeline(sixStates);
    const std::vector<std::string> missing = six.CheckDraw();
    CHECK(missing.size() == 6u);
    for (const char* vuid : {"07840", "07841", "07842", "07843", "07844", "07845"}) CHECK(Says(missing, vuid));
    for (const char* name : {"VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY", "VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE",
                             "VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE", "VK_DYNAMIC_STATE_DEPTH_COMPARE_OP"})
        CHECK(Says(missing, name));
    const std::array<VkDynamicState, 2> viewport{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    DynamicStateTracker vs;
    vs.BindPipeline(viewport);
    CHECK(Says(vs.CheckDraw(), "07831"));
    CHECK(Says(vs.CheckDraw(), "07832"));
    CHECK(Says(vs.CheckDraw(), "VK_DYNAMIC_STATE_VIEWPORT"));
    CHECK(Says(vs.CheckDraw(), "VK_DYNAMIC_STATE_SCISSOR"));
}

FRG_TEST("A pipeline that has a state static makes an earlier value of it invalid",
         "The specification: a dynamic value persists until \"made invalid by binding a pipeline in which that state is "
         "statically specified\". Lesson 100 measured the layer (1.4.357) reporting it.",
         "BindPipeline keeps a value only for a state the new pipeline also leaves dynamic.")
{
    const std::array<VkDynamicState, 2> two{VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE};
    DynamicStateTracker t;
    t.BindPipeline(two);
    t.Set(VK_DYNAMIC_STATE_CULL_MODE);
    t.Set(VK_DYNAMIC_STATE_FRONT_FACE);
    t.BindPipeline({});                              // every state static
    CHECK(t.CheckDraw().empty());
    t.BindPipeline(two);
    CHECK(t.CheckDraw().size() == 2u);               // both made invalid
    t.Set(VK_DYNAMIC_STATE_CULL_MODE);
    CHECK(Says(t.CheckDraw(), "07841"));
    const std::array<VkDynamicState, 1> cullOnly{VK_DYNAMIC_STATE_CULL_MODE};
    t.Set(VK_DYNAMIC_STATE_FRONT_FACE);
    t.BindPipeline(cullOnly);                        // front face static here
    t.BindPipeline(two);
    const std::vector<std::string> after = t.CheckDraw();
    CHECK(after.size() == 1u);
    CHECK(Says(after, "07841"));                     // the cull mode survived, the front face did not
}

FRG_TEST("A value set for a state the bound pipeline has static is reported",
         "Lesson 100 measured 08608 for vkCmdSetCullMode after binding a pipeline with its cull mode static; with the "
         "call let through, the course's GPU drew with the value set, not the pipeline's.",
         "The states set since the bind, each once, checked against the bound pipeline's dynamic ones.")
{
    DynamicStateTracker t;
    t.BindPipeline({});
    t.Set(VK_DYNAMIC_STATE_CULL_MODE);
    t.Set(VK_DYNAMIC_STATE_CULL_MODE);               // set twice: still one state set, one problem
    const std::vector<std::string> p = t.CheckDraw();
    REQUIRE(p.size() == 1u);
    CHECK(Says(p, "08608"));
    CHECK(Says(p, "VK_DYNAMIC_STATE_CULL_MODE"));
    t.BindPipeline({});                              // a new bind: nothing set since it
    CHECK(t.CheckDraw().empty());
}

FRG_TEST("One pipeline draws an object and its mirror image with the same faces culled",
         "Lesson 100 measured one pipeline doing what four static ones did: A culled and B drawn with front CCW, and the "
         "same mirrored with front CW; with the depth test off, the far triangle drawn over the near one; with the "
         "depth write off, a farther triangle drawn over a nearer one; with GREATER, the farther one kept.",
         "DrawStateDynamics in the pipeline; RecordDrawState before the draws, with FrontFaceFor(Mirrors(...)); each "
         "of the six from the DrawState given.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        DynamicStateTracker tracker;
        tracker.BindPipeline(DrawStateDynamics());
        const std::array<float, 16> mirror = Scale(-1.0f, 1.0f, 1.0f);
        const std::vector<uint32_t> plain = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            RecordDrawState(cmd, DrawState{}, &tracker);
            push(Push{{-0.5f, 0.0f}, 1.0f, 0.5f, 0u});
            push(Push{{0.5f, 0.0f}, 1.0f, 0.5f, 1u});
        });
        CHECK(tracker.CheckDraw().empty());
        const std::vector<uint32_t> mirrored = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            DrawState s;
            s.frontFace = FrontFaceFor(VK_FRONT_FACE_COUNTER_CLOCKWISE, Mirrors(mirror));
            RecordDrawState(cmd, s);
            push(Push{{-0.5f, 0.0f}, -1.0f, 0.5f, 0u});
            push(Push{{0.5f, 0.0f}, -1.0f, 0.5f, 1u});
        });
        CHECK_MESSAGE(plain[0] == 0u, "triangle A, a back face, covered " << plain[0] << " pixels");
        CHECK(plain[1] > 0u);
        CHECK_MESSAGE(mirrored[0] == plain[0], "mirrored, triangle A covered " << mirrored[0] << " pixels");
        CHECK(mirrored[1] == plain[1]);
        const std::vector<uint32_t> overlay = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            DrawState s;
            s.cullMode = VK_CULL_MODE_NONE;
            s.depthTest = false;
            RecordDrawState(cmd, s);
            push(Push{{0.0f, 0.0f}, 1.0f, 0.2f, 0u});   // near
            push(Push{{0.0f, 0.0f}, 1.0f, 0.8f, 2u});   // far, drawn over it
        });
        CHECK(overlay[0] == 0u);
        CHECK(overlay[2] == plain[1]);
        const std::vector<uint32_t> noWrite = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            DrawState s;
            s.cullMode = VK_CULL_MODE_NONE;
            s.depthWrite = false;                       // the test on, LESS: the depth stays the clear value, 1
            RecordDrawState(cmd, s);
            push(Push{{0.0f, 0.0f}, 1.0f, 0.5f, 0u});
            push(Push{{0.0f, 0.0f}, 1.0f, 0.8f, 2u});   // farther, and still drawn over it
        });
        CHECK_MESSAGE(noWrite[0] == 0u, "the depth write off: the nearer triangle kept " << noWrite[0] << " pixels");
        CHECK(noWrite[2] == plain[1]);
        const std::vector<uint32_t> greater = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            DrawState s;
            s.cullMode = VK_CULL_MODE_NONE;
            s.depthCompare = VK_COMPARE_OP_ALWAYS;      // the first written whatever the clear value
            RecordDrawState(cmd, s);
            push(Push{{0.0f, 0.0f}, 1.0f, 0.5f, 0u});
            s.depthCompare = VK_COMPARE_OP_GREATER;
            RecordDrawState(cmd, s);
            push(Push{{0.0f, 0.0f}, 1.0f, 0.8f, 2u});   // farther: with GREATER, it passes
        });
        CHECK_MESSAGE(greater[0] == 0u, "GREATER: the nearer triangle kept " << greater[0] << " pixels");
        CHECK(greater[2] == plain[1]);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A stencil state set at draw time masks the next draw",
         "DrawState's stencil is set with the six other states: one draw writes 1 where it covers, the next draws only "
         "where 1 was written. A stencil wrongly recorded draws the second triangle whole, or not at all.",
         "StencilStateDynamics in the pipeline; RecordDrawState records RecordStencilState(*state.stencil) when it has one: "
         "the test enable, then each face's ops, compare mask, write mask and reference.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        // A format with depth and stencil the device can draw into: the specification requires one of these two.
        // D24_UNORM_S8_UINT first: with the stencil test on, lavapipe (Mesa 25.2.8) crashed in 45 of 80 runs on
        // D32_SFLOAT_S8_UINT, reading address 0xFFFFFFFFFFFFFFFF on one of its threads; in 0 of 150 on D24 (3 December).
        VkFormat format = VK_FORMAT_UNDEFINED;
        for (const VkFormat f : {VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT})
        {
            VkFormatProperties fp{};
            vkGetPhysicalDeviceFormatProperties(kit->gpu.device.PhysicalHandle(), f, &fp);
            if (format == VK_FORMAT_UNDEFINED && (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)) format = f;
        }
        REQUIRE(format != VK_FORMAT_UNDEFINED);
        DrawState flat;
        flat.cullMode = VK_CULL_MODE_NONE;
        flat.depthTest = false;
        flat.stencil = StencilState{};
        flat.stencil->test = false;   // listed dynamic, so set every draw: off
        const std::vector<uint32_t> whole = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            RecordDrawState(cmd, flat);
            push(Push{{0.0f, 0.0f}, 1.0f, 0.5f, 0u});
            push(Push{{0.25f, 0.0f}, 1.0f, 0.5f, 1u});   // drawn over part of the first
        }, format);
        DynamicStateTracker tracker;
        const auto six = DrawStateDynamics();
        std::vector<VkDynamicState> listed(six.begin(), six.end());
        for (const VkDynamicState s : StencilStateDynamics()) listed.push_back(s);
        tracker.BindPipeline(listed);
        const std::vector<uint32_t> masked = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            DrawState write = flat;
            write.stencil = StencilState{};
            write.stencil->front.passOp = write.stencil->back.passOp = VK_STENCIL_OP_REPLACE;
            write.stencil->front.reference = write.stencil->back.reference = 1u;
            RecordDrawState(cmd, write, &tracker);
            push(Push{{0.0f, 0.0f}, 1.0f, 0.5f, 0u});
            DrawState test = flat;
            test.stencil = StencilState{};
            test.stencil->front.compareOp = test.stencil->back.compareOp = VK_COMPARE_OP_EQUAL;
            test.stencil->front.reference = test.stencil->back.reference = 1u;
            RecordDrawState(cmd, test, &tracker);
            push(Push{{0.25f, 0.0f}, 1.0f, 0.5f, 1u});
        }, format);
        const std::vector<std::string> unset = tracker.CheckDraw();
        CHECK_MESSAGE(unset.empty(), "the tracker reports: " << (unset.empty() ? std::string() : unset.front()));
        const std::vector<uint32_t> alone = DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
            RecordDrawState(cmd, flat);
            push(Push{{0.0f, 0.0f}, 1.0f, 0.5f, 0u});
        }, format);
        CHECK_MESSAGE(masked[1] > 0u, "the second triangle drew nothing where the first wrote 1");
        CHECK_MESSAGE(masked[1] < whole[1], "the second triangle drew " << masked[1] << " pixels, as many as without the "
                                            "stencil (" << whole[1] << "): the test let it through outside the first");
        CHECK_MESSAGE(masked[0] + masked[1] == alone[0], "the two cover " << masked[0] + masked[1] << " pixels, the first "
                                                         "alone " << alone[0] << ": the second drew outside the first");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A topology set at draw time is the one drawn",
         "Lesson 100 measured a triangle-list pipeline with its topology dynamic, on a device made with "
         "VK_EXT_extended_dynamic_state3, drawing its 3 vertices as LINE_LIST: one line, 20 pixels, where the triangle "
         "was 200. Without the extension the layer (1.4.357) reported 07500 for it.",
         "vkCmdSetPrimitiveTopology from DrawState::topology.")
{
    FRG_REQUIRE_GPU();
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const DynamicStateSupport s = QueryDynamicState(gpu.device.PhysicalHandle());
        FRG_REQUIRE_GPU_SUPPORT(s.extension3 && s.topologyUnrestricted,
                                "the GPU lacks VK_EXT_extended_dynamic_state3 or its dynamicPrimitiveTopologyUnrestricted");
    }
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddRequiredExtension(VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME); });
        const auto draw = [&](VkPrimitiveTopology topology) {
            return DrawAndCount(*kit, [&](VkCommandBuffer cmd, const std::function<void(const Push&)>& push) {
                DrawState s;
                s.cullMode = VK_CULL_MODE_NONE;
                s.topology = topology;
                RecordDrawState(cmd, s);
                push(Push{{0.0f, 0.0f}, 1.0f, 0.5f, 0u});
            });
        };
        const std::vector<uint32_t> triangle = draw(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        const std::vector<uint32_t> line = draw(VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
        CHECK(triangle[0] > 100u);
        CHECK_MESSAGE((line[0] > 0u && line[0] < 40u), "LINE_LIST covered " << line[0] << " pixels, the triangle " << triangle[0]);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
