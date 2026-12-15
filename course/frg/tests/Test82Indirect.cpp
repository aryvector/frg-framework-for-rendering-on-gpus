/**
 * @file    Test82Indirect.cpp
 * @brief   Lesson 82. What the device allows, the bytes a call reads, the rules of a call, the commands the layer's
 *          default checks cannot see, and draws that identify themselves, drawn on the GPU.
 */
#include "GpuKit.hpp"
#include "Test82Spirv.hpp"
#include "TestSupport.hpp"
#include <Resources/Image.hpp>
#include <Commands/IndirectCommands.hpp>

#include <cstring>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

TEST_SUITE("L82")
{

namespace
{
/// The course's GPU as Lesson 82, Step 2 measured it (renders/make.out, lines 3 and 4).
IndirectLimits Measured()
{
    IndirectLimits l;
    l.multiDrawIndirect = true;
    l.drawIndirectFirstInstance = true;
    l.maxDrawIndirectCount = 4294967295u;
    return l;
}
constexpr uint32_t kDraw = sizeof(VkDrawIndirectCommand);
constexpr uint32_t kIndexed = sizeof(VkDrawIndexedIndirectCommand);
constexpr VkBufferUsageFlags kIndirect = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;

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

/// Draws @p commands with one vkCmdDrawIndirect into a 64 x 64 target and returns, for each draw number 0 to 15, the
/// pixels of its colour.
std::vector<uint32_t> DrawAndCount(FRG::Test::Kit& kit, const std::vector<VkDrawIndirectCommand>& commands)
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
    Buffer draws = FRG::Test::MakeBuffer(kit, commands.size() * kDraw, kIndirect, MemoryUsage::HostVisible);
    std::memcpy(draws.MappedData(), commands.data(), commands.size() * kDraw);
    Buffer pixels = FRG::Test::MakeBuffer(kit, 64u * 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    FRG::Test::Run(kit, [&](VkCommandBuffer cmd) {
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
        vkCmdDrawIndirect(cmd, draws.Handle(), 0u, uint32_t(commands.size()), kDraw);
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

FRG_TEST("The limits are what the device reports",
         "Lesson 82 measured the course's GPU with both features and a maxDrawIndirectCount of 4294967295. A GPU without "
         "multiDrawIndirect has a maximum of 1, and one indirect call is at most one draw.",
         "vkGetPhysicalDeviceFeatures for the two features; vkGetPhysicalDeviceProperties for the limit.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        VkPhysicalDeviceFeatures f;
        vkGetPhysicalDeviceFeatures(gpu.device.PhysicalHandle(), &f);
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(gpu.device.PhysicalHandle(), &p);
        const IndirectLimits l = QueryIndirectLimits(gpu.device.PhysicalHandle());
        CHECK(l.multiDrawIndirect == (f.multiDrawIndirect == VK_TRUE));
        CHECK(l.drawIndirectFirstInstance == (f.drawIndirectFirstInstance == VK_TRUE));
        CHECK(l.maxDrawIndirectCount == p.limits.maxDrawIndirectCount);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The last command needs only its own size, not a whole stride",
         "The specification counts the bytes as \"stride × (drawCount - 1) + offset + sizeof(VkDrawIndirectCommand)\"; "
         "a buffer of exactly that is valid.",
         "offset + (drawCount - 1) * stride + commandSize; given in the header.")
{
    CHECK(IndirectBytesNeeded(0u, 4u, 32u, kDraw) == 3u * 32u + 16u);
    CHECK(IndirectBytesNeeded(64u, 1u, 32u, kDraw) == 64u + 16u);
    CHECK(IndirectBytesNeeded(128u, 0u, 16u, kDraw) == 128u);   // drawCount - 1 would wrap: no commands, no bytes
}

FRG_TEST("A correct call has no problem",
         "A check that fires on a correct call teaches its reader to ignore it.",
         "Every rule checked; none broken.")
{
    CHECK(ValidateIndirectDraw(4096u, kIndirect, 0u, 100u, kDraw, kDraw, Measured()).empty());
    CHECK(ValidateIndirectDraw(4096u, kIndirect, 0u, 4u, 20u, kIndexed, Measured()).empty());
}

FRG_TEST("Many draws without multiDrawIndirect are reported, one or none are not",
         "The feature's description: without it, drawCount \"must be 0 or 1\". Lesson 82 measured the layer reporting "
         "VUID-vkCmdDrawIndirect-drawCount-02718 for 16; with the call let go on, the course's GPU drew all 16.",
         "A drawCount above 1 needs the feature; above maxDrawIndirectCount it is refused too.")
{
    IndirectLimits l = Measured();
    l.multiDrawIndirect = false;
    l.maxDrawIndirectCount = 1u;
    const std::vector<std::string> p = ValidateIndirectDraw(4096u, kIndirect, 0u, 4u, kDraw, kDraw, l);
    REQUIRE(p.size() == 2u);
    CHECK(Ends(p, "02718"));
    CHECK(p[1].find("maxDrawIndirectCount") != std::string::npos);
    CHECK_MESSAGE(Ends({p[1]}, "VUID-vkCmdDrawIndirect-drawCount-02719)"), p[1]);
    CHECK(ValidateIndirectDraw(4096u, kIndirect, 0u, 1u, kDraw, kDraw, l).empty());
    CHECK(ValidateIndirectDraw(4096u, kIndirect, 0u, 0u, kDraw, kDraw, l).empty());
}

FRG_TEST("A stride below the command, or not a multiple of 4, is reported",
         "Lesson 82 measured a stride of 12 for 16-byte commands: VUID-vkCmdDrawIndirect-drawCount-00476, and, with the "
         "call let go on, 2 squares drawn of 16, each command read partly from the next.",
         "With more than one draw: the stride a multiple of 4 and at least the command's size.")
{
    CHECK(Ends(ValidateIndirectDraw(4096u, kIndirect, 0u, 4u, 12u, kDraw, Measured()), "00476"));
    CHECK(Ends(ValidateIndirectDraw(4096u, kIndirect, 0u, 4u, 18u, kDraw, Measured()), "00476"));
    CHECK(ValidateIndirectDraw(4096u, kIndirect, 0u, 1u, 12u, kDraw, Measured()).empty());   // one draw: no stride is used
}

FRG_TEST("An offset that is not a multiple of 4 is reported",
         "Lesson 82 measured an offset of 2: VUID-vkCmdDrawIndirect-offset-02710, even for drawing what was there.",
         "offset % 4, for any drawCount.")
{
    const std::vector<std::string> p = ValidateIndirectDraw(4096u, kIndirect, 6u, 1u, kDraw, kDraw, Measured());
    REQUIRE(p.size() == 1u);
    CHECK(Ends(p, "02710"));
}

FRG_TEST("A buffer too small for the last command is reported",
         "Lesson 82 measured 16 commands in 240 bytes: VUID 00488, and, the call let go on, a read past the buffer; one command "
         "in 12 bytes: 00487, and nothing drawn.",
         "Against IndirectBytesNeeded; 00488 for more than one command, 00487 for one.")
{
    CHECK(Ends(ValidateIndirectDraw(240u, kIndirect, 0u, 16u, kDraw, kDraw, Measured()), "00488"));
    CHECK(ValidateIndirectDraw(256u, kIndirect, 0u, 16u, kDraw, kDraw, Measured()).empty());
    CHECK(Ends(ValidateIndirectDraw(12u, kIndirect, 0u, 1u, kDraw, kDraw, Measured()), "00487"));
    // No draws read nothing, and the specification has no size rule for them: Lesson 82 measured 0 draws at an offset of
    // 64 in a buffer of 16 bytes, and the layer said nothing.
    CHECK(ValidateIndirectDraw(16u, kIndirect, 64u, 0u, kDraw, kDraw, Measured()).empty());
}

FRG_TEST("An indexed call's problems carry vkCmdDrawIndexedIndirect's VUIDs",
         "Lesson 82 measured vkCmdDrawIndexedIndirect breaking the same rules: the layer named each after that command, "
         "with other numbers for the stride (00528) and the size (00540, 00539). A problem that names the other command's "
         "rule cannot be matched with what the layer prints.",
         "A commandSize of 20 is vkCmdDrawIndexedIndirect's: \"(VUID-vkCmdDrawIndexedIndirect-\" and its numbers.")
{
    IndirectLimits l = Measured();
    l.multiDrawIndirect = false;
    l.maxDrawIndirectCount = 1u;
    const std::vector<std::string> p = ValidateIndirectDraw(16u, 0u, 2u, 4u, 16u, kIndexed, l);
    const char* want[6] = {"VUID-vkCmdDrawIndexedIndirect-buffer-02709)", "VUID-vkCmdDrawIndexedIndirect-offset-02710)",
                           "VUID-vkCmdDrawIndexedIndirect-drawCount-02718)", "VUID-vkCmdDrawIndexedIndirect-drawCount-02719)",
                           "VUID-vkCmdDrawIndexedIndirect-drawCount-00528)", "VUID-vkCmdDrawIndexedIndirect-drawCount-00540)"};
    for (const char* w : want) CHECK_MESSAGE(Ends(p, w), "no problem ends " << w);
    for (const std::string& problem : p)
        CHECK_MESSAGE(problem.find("vkCmdDrawIndirect-") == std::string::npos, "an indexed call's problem: " << problem);
    CHECK(Ends(ValidateIndirectDraw(16u, kIndirect, 0u, 1u, kIndexed, kIndexed, Measured()),
               "VUID-vkCmdDrawIndexedIndirect-drawCount-00539)"));
    CHECK(ValidateIndirectDraw(4096u, kIndirect, 0u, 4u, 20u, kIndexed, Measured()).empty());
}

FRG_TEST("A buffer made without INDIRECT_BUFFER usage is reported",
         "Lesson 82 measured VUID-vkCmdDrawIndirect-buffer-02709 for a storage buffer, and, the call let go on, the "
         "course's GPU drawing from it.",
         "The usage must include VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT.")
{
    const std::vector<std::string> p =
        ValidateIndirectDraw(4096u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 0u, 4u, kDraw, kDraw, Measured());
    REQUIRE(p.size() == 1u);
    CHECK(Ends(p, "02709"));
}

FRG_TEST("Every broken rule is reported",
         "One problem a run means one fix a run.",
         "Collect them all; do not return at the first.")
{
    IndirectLimits l = Measured();
    l.multiDrawIndirect = false;
    CHECK(ValidateIndirectDraw(8u, 0u, 2u, 4u, 18u, kDraw, l).size() == 5u);
}

FRG_TEST("Each built draw identifies itself through firstInstance",
         "That field arrives in the vertex shader as gl_InstanceIndex: Lesson 82's 16 commands placed 16 squares, and "
         "the same commands with firstInstance 0 put all 16 on the first.",
         "One instance each from vertex 0, firstInstance the command's index.")
{
    const std::vector<VkDrawIndirectCommand> draws = BuildSelfIdentifyingDraws(5u, 36u);
    REQUIRE(draws.size() == 5u);
    for (uint32_t i = 0; i < 5u; ++i)
    {
        CHECK(draws[i].firstInstance == i);
        CHECK(draws[i].vertexCount == 36u);
        CHECK(draws[i].instanceCount == 1u);
        CHECK(draws[i].firstVertex == 0u);
    }
    CHECK(BuildSelfIdentifyingDraws(0u, 3u).empty());
}

FRG_TEST("A firstInstance the device does not allow is reported, command by command",
         "The layer's default checks do not read the buffer: Lesson 82 drew 16 commands with firstInstance i on a device "
         "made without drawIndirectFirstInstance, and the layer said nothing; only its GPU-assisted validation, off by "
         "default, reported it, and the 16 were still drawn.",
         "Without the feature, every command whose firstInstance is not 0; with it, none.")
{
    IndirectLimits l = Measured();
    l.drawIndirectFirstInstance = false;
    const std::vector<uint32_t> bad = FirstInstanceViolations(BuildSelfIdentifyingDraws(4u, 3u), l);
    REQUIRE(bad.size() == 3u);
    CHECK(bad[0] == 1u);
    CHECK(bad[1] == 2u);
    CHECK(bad[2] == 3u);
    CHECK(FirstInstanceViolations(BuildSelfIdentifyingDraws(4u, 3u), Measured()).empty());
}

FRG_TEST("One indirect call of self-identifying draws draws each in its place",
         "The whole point: one vkCmdDrawIndirect, sixteen draws, each finding its own place from gl_InstanceIndex alone.",
         "BuildSelfIdentifyingDraws(16, 6) in a buffer of INDIRECT_BUFFER usage, drawn with drawCount 16.")
{
    FRG_REQUIRE_GPU();
    {
        FRG::Test::Gpu probe = FRG::Test::MakeGpu();
        const IndirectLimits l = QueryIndirectLimits(probe.device.PhysicalHandle());
        FRG_REQUIRE_GPU_SUPPORT(l.multiDrawIndirect && l.drawIndirectFirstInstance && l.maxDrawIndirectCount >= 16u,
                                "the GPU lacks multiDrawIndirect or drawIndirectFirstInstance, or its maxDrawIndirectCount is below 16");
    }
    const FRG::Test::ValidationWatch watch;
    {
        static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        features.features.multiDrawIndirect = VK_TRUE;
        features.features.drawIndirectFirstInstance = VK_TRUE;
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddExtensionStruct(&features); });
        const std::vector<VkDrawIndirectCommand> commands = BuildSelfIdentifyingDraws(16u, 6u);
        CHECK(ValidateIndirectDraw(commands.size() * kDraw, kIndirect, 0u, 16u, kDraw, kDraw,
                                   QueryIndirectLimits(kit->gpu.device.PhysicalHandle())).empty());
        const std::vector<uint32_t> byDraw = DrawAndCount(*kit, commands);
        for (uint32_t i = 0; i < 16u; ++i) CHECK_MESSAGE(byDraw[i] == 64u, "draw " << i << " covered " << byDraw[i] << " pixels");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
