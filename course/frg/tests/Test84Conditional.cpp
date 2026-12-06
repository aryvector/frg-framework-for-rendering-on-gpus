/**
 * @file    Test84Conditional.cpp
 * @brief   Lesson 84. What the device supports, when commands run, the rules of a predicate, the two commands, and a
 *          predicate written on the GPU from an occlusion query.
 */
#include "GpuKit.hpp"
#include "Test82Spirv.hpp"
#include "TestSupport.hpp"
#include <Commands/ConditionalRendering.hpp>
#include <Resources/Image.hpp>

#include <cstring>
#include <functional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

TEST_SUITE("L84")
{

namespace
{
const VkBufferUsageFlags kPredicate = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

bool Ends(const std::vector<std::string>& problems, const char* vuid)
{
    for (const std::string& p : problems)
        if (p.find(vuid) != std::string::npos) return true;
    return false;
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

bool CanCondition()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    return QueryConditionalRendering(gpu.device.PhysicalHandle()).conditionalRendering;
}

std::unique_ptr<FRG::Test::Kit> MakeConditionalKit()
{
    static VkPhysicalDeviceConditionalRenderingFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};
    features.conditionalRendering = VK_TRUE;
    return FRG::Test::MakeKit([](DeviceBuilder& b) {
        b.AddRequiredExtension(VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME).AddExtensionStruct(&features);
    });
}

/// Records @p before outside the rendering, then @p inside it with the square pipeline bound (Lesson 82's shaders: draw
/// i is an 8 x 8 square at (16 (i % 4), 16 (i / 4)), red i + 1), into a 64 x 64 target; returns, for each draw 0 to
/// 15, the pixels of its colour.
std::vector<uint32_t> DrawAndCount(FRG::Test::Kit& kit, const std::function<void(VkCommandBuffer)>& before,
                                   const std::function<void(VkCommandBuffer, const std::function<void()>&)>& inside)
{
    const VkDevice d = kit.gpu.device.Handle();
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {64u, 64u, 1u};
    ii.mipLevels = ii.arrayLayers = 1u;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkImage image = VK_NULL_HANDLE;
    REQUIRE(vkCreateImage(d, &ii, nullptr, &image) == VK_SUCCESS);
    VkMemoryRequirements r;
    vkGetImageMemoryRequirements(d, image, &r);
    uint32_t type = 0u;
    while (!((r.memoryTypeBits >> type) & 1u)) ++type;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = type;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    REQUIRE(vkAllocateMemory(d, &ai, nullptr, &memory) == VK_SUCCESS);
    REQUIRE(vkBindImageMemory(d, image, memory, 0u) == VK_SUCCESS);
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = ii.format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkImageView view = VK_NULL_HANDLE;
    REQUIRE(vkCreateImageView(d, &vi, nullptr, &view) == VK_SUCCESS);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout layout = VK_NULL_HANDLE;
    REQUIRE(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS);
    const VkShaderModule vs = Module(d, test82::k_square_vert), fs = Module(d, test82::k_id_frag);
    const VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    const VkViewport vp{0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {64u, 64u}};
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = vps.scissorCount = 1u;
    vps.pViewports = &vp;
    vps.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1u;
    cb.pAttachments = &cba;
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &ii.format;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = 2u;
    gp.pStages = stages;
    gp.pVertexInputState = &vin;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pColorBlendState = &cb;
    gp.layout = layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult made = vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
    vkDestroyShaderModule(d, vs, nullptr);
    vkDestroyShaderModule(d, fs, nullptr);
    REQUIRE(made == VK_SUCCESS);
    Buffer pixels = FRG::Test::MakeBuffer(kit, 64u * 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    FRG::Test::Run(kit, [&](VkCommandBuffer cmd) {
        before(cmd);
        TransitionImage(cmd, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = view;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
        info.renderArea = {{0, 0}, {64u, 64u}};
        info.layerCount = 1u;
        info.colorAttachmentCount = 1u;
        info.pColorAttachments = &ca;
        vkCmdBeginRendering(cmd, &info);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        // inside may end the rendering to record what must be outside it, and call again() to begin it once more
        auto again = [&]() {
            ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
            vkCmdBeginRendering(cmd, &info);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        };
        inside(cmd, again);
        vkCmdEndRendering(cmd);
        TransitionImage(cmd, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {64u, 64u, 1u};
        vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, pixels.Handle(), 1u, &region);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
    });
    std::vector<uint32_t> byDraw(16u, 0u);
    const auto* texels = static_cast<const uint8_t*>(pixels.MappedData());
    for (uint32_t t = 0; t < 64u * 64u; ++t)
        if (texels[4u * t] >= 1u && texels[4u * t] <= 16u) ++byDraw[texels[4u * t] - 1u];
    vkDestroyPipeline(d, pipeline, nullptr);
    vkDestroyPipelineLayout(d, layout, nullptr);
    vkDestroyImageView(d, view, nullptr);
    vkDestroyImage(d, image, nullptr);
    vkFreeMemory(d, memory, nullptr);
    return byDraw;
}
} // namespace

FRG_TEST("The support is what Vulkan reports for it",
         "Lesson 84 measured the course's GPU with conditionalRendering and without inheritedConditionalRendering: "
         "a secondary command buffer cannot run inside a condition of its primary's there.",
         "The extension asked for by name; its feature structure in the pNext of vkGetPhysicalDeviceFeatures2, only "
         "with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME) == 0;
        const ConditionalSupport s = QueryConditionalRendering(p);
        CHECK(s.extension == has);
        if (has)
        {
            VkPhysicalDeviceConditionalRenderingFeaturesEXT c{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &c};
            vkGetPhysicalDeviceFeatures2(p, &f2);
            CHECK(s.conditionalRendering == (c.conditionalRendering == VK_TRUE));
            CHECK(s.inheritedConditionalRendering == (c.inheritedConditionalRendering == VK_TRUE));
        }
        else
            CHECK_FALSE((s.conditionalRendering || s.inheritedConditionalRendering));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Commands run on a predicate that is not 0, or inverted, on 0",
         "Lesson 84 measured predicates of 1 and 256 running the draws, 0 skipping them, and 0 inverted running them.",
         "(predicate != 0) != inverted.")
{
    CHECK(Executes(1u, false));
    CHECK(Executes(256u, false));
    CHECK(Executes(0xFFFFFFFFu, false));
    CHECK_FALSE(Executes(0u, false));
    CHECK(Executes(0u, true));
    CHECK_FALSE(Executes(1u, true));
}

FRG_TEST("A predicate in the right place has no problem",
         "A check that fires on a correct predicate teaches its reader to ignore it.",
         "The usage, the offset a multiple of 4, 4 bytes from it inside the buffer.")
{
    CHECK(ValidatePredicate(kPredicate, 16u, 0u).empty());
    CHECK(ValidatePredicate(kPredicate, 16u, 12u).empty());   // the last 4 bytes
}

FRG_TEST("A buffer made without the usage, a misaligned offset and one past the end are reported",
         "Lesson 84 measured the layer reporting each: 01982 for the usage, 01984 for an offset of 2, 01983 for an "
         "offset of 16 in 16 bytes. With the call let through, the GPU read something anyway each time; under the "
         "tests' messenger the begin is not recorded at all.",
         "One problem a rule, each ending with its VUID; all of them collected.")
{
    CHECK(Ends(ValidatePredicate(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16u, 0u), "01982"));
    CHECK(Ends(ValidatePredicate(kPredicate, 16u, 2u), "01984"));
    CHECK(Ends(ValidatePredicate(kPredicate, 16u, 16u), "01983"));
    CHECK(Ends(ValidatePredicate(kPredicate, 16u, 13u), "01983"));   // 13 + 4 is past 16
    CHECK(Ends(ValidatePredicate(kPredicate, 16u, 100u), "01983"));
    CHECK(ValidatePredicate(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16u, 18u).size() == 3u);
}

FRG_TEST("A predicate a copy writes needs TRANSFER_DST usage too",
         "Lesson 84 measured a query's count copied into a predicate made with the conditional rendering usage "
         "alone: the layer reported VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825 for the copy, though every rule of the "
         "predicate's place was kept.",
         "With writtenByCopy, the usage without VK_BUFFER_USAGE_TRANSFER_DST_BIT: a problem ending with 00825.")
{
    const VkBufferUsageFlags conditionOnly = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT;
    CHECK(ValidatePredicate(conditionOnly, 16u, 0u).empty());   // written by the CPU, say: no copy, no such rule
    const std::vector<std::string> p = ValidatePredicate(conditionOnly, 16u, 0u, true);
    REQUIRE(p.size() == 1u);
    CHECK(Ends(p, "(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825)"));
    CHECK(ValidatePredicate(kPredicate, 16u, 0u, true).empty());
    CHECK(ValidatePredicate(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16u, 18u, true).size() == 4u);
}

FRG_TEST("A device made without the extension has no commands to load",
         "The two commands belong to VK_EXT_conditional_rendering: a device made without it gives null for both.",
         "vkGetDeviceProcAddr for each; either null is FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        Result<ConditionalRendering> c = ConditionalRendering::Load(gpu.device);
        REQUIRE_FALSE(c);
        CHECK(c.GetError().Code() == ErrorCode::FeatureUnsupported);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Draws inside a condition run as the predicate says, and those outside always",
         "The point of the extension: Lesson 84 measured the draws inside a condition of 0 skipped and those before it "
         "drawn, and the same condition inverted drawing them all.",
         "Load the two commands; Begin with the buffer, the offset and the flag; End.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanCondition(), "the GPU lacks conditional rendering");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeConditionalKit();
        Result<ConditionalRendering> c = ConditionalRendering::Load(kit->gpu.device);
        REQUIRE_MESSAGE(c, (c ? "" : c.GetError().Detail()));
        Buffer predicate = FRG::Test::MakeBuffer(*kit, 8u, kPredicate, MemoryUsage::HostVisible);
        const uint32_t values[2] = {0u, 1u};
        std::memcpy(predicate.MappedData(), values, 8u);
        const std::vector<uint32_t> px = DrawAndCount(*kit, [](VkCommandBuffer) {}, [&](VkCommandBuffer cmd, const std::function<void()>&) {
            vkCmdDraw(cmd, 6u, 1u, 0u, 0u);   // draw 0: no condition
            c->Begin(cmd, predicate.Handle(), 0u);   // the 0
            vkCmdDraw(cmd, 6u, 1u, 0u, 1u);
            c->End(cmd);
            c->Begin(cmd, predicate.Handle(), 4u);   // the 1
            vkCmdDraw(cmd, 6u, 1u, 0u, 2u);
            c->End(cmd);
            c->Begin(cmd, predicate.Handle(), 0u, true);   // the 0, inverted
            vkCmdDraw(cmd, 6u, 1u, 0u, 3u);
            c->End(cmd);
        });
        CHECK(px[0] == 64u);
        CHECK_MESSAGE(px[1] == 0u, "a draw on a predicate of 0 covered " << px[1] << " pixels");
        CHECK(px[2] == 64u);
        CHECK(px[3] == 64u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A predicate written from an occlusion query decides a draw with no CPU read",
         "Lesson 84 measured an object drawn after a box in the open and skipped after a box behind an occluder: the "
         "query's count copied to the predicate on the GPU, a barrier, and the condition.",
         "vkCmdCopyQueryPoolResults of one 32-bit value with WAIT, outside any rendering; a barrier from COPY's "
         "TRANSFER_WRITE to CONDITIONAL_RENDERING's CONDITIONAL_RENDERING_READ.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanCondition(), "the GPU lacks conditional rendering");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeConditionalKit();
        Result<ConditionalRendering> c = ConditionalRendering::Load(kit->gpu.device);
        REQUIRE_MESSAGE(c, (c ? "" : c.GetError().Detail()));
        Buffer predicate = FRG::Test::MakeBuffer(*kit, 8u, kPredicate, MemoryUsage::HostVisible);
        std::memset(predicate.MappedData(), 0xEE, 8u);
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryType = VK_QUERY_TYPE_OCCLUSION;
        qi.queryCount = 2u;
        VkQueryPool pool = VK_NULL_HANDLE;
        REQUIRE(vkCreateQueryPool(kit->gpu.device.Handle(), &qi, nullptr, &pool) == VK_SUCCESS);
        const std::vector<uint32_t> px = DrawAndCount(
            *kit, [&](VkCommandBuffer cmd) { vkCmdResetQueryPool(cmd, pool, 0u, 2u); },
            [&](VkCommandBuffer cmd, const std::function<void()>& again) {
                vkCmdBeginQuery(cmd, pool, 0u, 0u);
                vkCmdDraw(cmd, 6u, 1u, 0u, 0u);    // a box in the open: draw 0, top-left
                vkCmdEndQuery(cmd, pool, 0u);
                vkCmdBeginQuery(cmd, pool, 1u, 0u);
                vkCmdDraw(cmd, 6u, 1u, 0u, 16u);   // a box out of sight: square 16 is below the target
                vkCmdEndQuery(cmd, pool, 1u);
                vkCmdEndRendering(cmd);
                RecordPredicateFromOcclusion(cmd, pool, 0u, predicate.Handle(), 0u);
                RecordPredicateFromOcclusion(cmd, pool, 1u, predicate.Handle(), 4u);
                again();
                c->Begin(cmd, predicate.Handle(), 0u);
                vkCmdDraw(cmd, 6u, 1u, 0u, 5u);    // its object
                c->End(cmd);
                c->Begin(cmd, predicate.Handle(), 4u);
                vkCmdDraw(cmd, 6u, 1u, 0u, 6u);    // its object
                c->End(cmd);
            });
        uint32_t written[2];
        std::memcpy(written, predicate.MappedData(), 8u);
        CHECK(written[0] == 64u);
        CHECK(written[1] == 0u);
        CHECK_MESSAGE(px[5] == 64u, "the object of the box in the open covered " << px[5] << " pixels");
        CHECK_MESSAGE(px[6] == 0u, "the object of the box out of sight covered " << px[6] << " pixels");
        vkDestroyQueryPool(kit->gpu.device.Handle(), pool, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
