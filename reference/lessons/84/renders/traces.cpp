// Lesson 84's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 84 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Commands/ConditionalRendering.cpp), which is linked first, so the
// answer's definitions are what runs.
// Steps 7, 9 and 10 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through renders/GpuKit.hpp, the tests' kit without doctest: the tests' messenger (StopReportedCalls returns VK_TRUE),
// and FRG's own, which counts each validation error (ValidationErrorsOnThisThread). DrawAndCount below is
// Test84Conditional.cpp's, with its REQUIREs made into Stop; renders/Test82Spirv.hpp is a copy of the tests' shaders.
// Step 8 needs no GPU.
#include <Commands/ConditionalRendering.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include "GpuKit.hpp"
#include "Test82Spirv.hpp"
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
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
using FRG::Test::Kit;

namespace
{
bool Ends(const std::string& s, const char* e)
{
    const size_t n = std::strlen(e);
    return s.size() >= n && s.compare(s.size() - n, n, e) == 0;
}
bool Starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
const char* const V01982 = "(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)";
const char* const V01984 = "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)";
const char* const V01983 = "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01983)";
const char* const V00825 = "(VUID-vkCmdCopyQueryPoolResults-dstBuffer-" "00825)";

std::unique_ptr<Kit> MakeConditionalKit()   // Test84Conditional.cpp's
{
    static VkPhysicalDeviceConditionalRenderingFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};
    features.conditionalRendering = VK_TRUE;
    return FRG::Test::MakeKit([](DeviceBuilder& b) {
        b.AddRequiredExtension(VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME).AddExtensionStruct(&features);
    });
}

VkShaderModule Module(VkDevice d, std::span<const uint32_t> words)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = words.size() * 4u;
    ci.pCode = words.data();
    VkShaderModule m = VK_NULL_HANDLE;
    if (vkCreateShaderModule(d, &ci, nullptr, &m) != VK_SUCCESS) FRG::Test::Stop("no shader module", "");
    return m;
}

/// Test84Conditional.cpp's DrawAndCount, REQUIRE made into Stop. Records @p before outside the rendering, then @p inside it with the square pipeline bound (Lesson 82's shaders: draw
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
    if (!(vkCreateImage(d, &ii, nullptr, &image) == VK_SUCCESS)) FRG::Test::Stop("DrawAndCount", "vkCreateImage");
    VkMemoryRequirements r;
    vkGetImageMemoryRequirements(d, image, &r);
    uint32_t type = 0u;
    while (!((r.memoryTypeBits >> type) & 1u)) ++type;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = type;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    if (!(vkAllocateMemory(d, &ai, nullptr, &memory) == VK_SUCCESS)) FRG::Test::Stop("DrawAndCount", "vkAllocateMemory");
    if (!(vkBindImageMemory(d, image, memory, 0u) == VK_SUCCESS)) FRG::Test::Stop("DrawAndCount", "vkBindImageMemory");
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = ii.format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkImageView view = VK_NULL_HANDLE;
    if (!(vkCreateImageView(d, &vi, nullptr, &view) == VK_SUCCESS)) FRG::Test::Stop("DrawAndCount", "vkCreateImageView");
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout layout = VK_NULL_HANDLE;
    if (!(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS)) FRG::Test::Stop("DrawAndCount", "vkCreatePipelineLayout");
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
    if (!(made == VK_SUCCESS)) FRG::Test::Stop("DrawAndCount", "made == VK_SUCCESS");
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

TRACE(step7)
{
    auto kit = MakeConditionalKit();   //~
    const Device& device = kit->gpu.device;   //~
    const uint64_t errors = ValidationErrorsOnThisThread();   //~
    VkPhysicalDeviceConditionalRenderingFeaturesEXT asked{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};   //~
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &asked};   //~
    vkGetPhysicalDeviceFeatures2(device.PhysicalHandle(), &f2);   //~
    ConditionalSupport s = QueryConditionalRendering(device.PhysicalHandle());
                                                  // s: extension true, conditionalRendering true,
                                                  //   inheritedConditionalRendering false, as in Step 2's case 1
    CHECK(s.extension && s.conditionalRendering && !s.inheritedConditionalRendering);
    CHECK(asked.conditionalRendering == VK_TRUE && asked.inheritedConditionalRendering == VK_FALSE);
    CHECK(ValidationErrorsOnThisThread() == errors);
    WRONG("inherited_from_other", s.inheritedConditionalRendering);
    WRONG("feature_struct_no_stype", s.extension && !s.conditionalRendering && ValidationErrorsOnThisThread() == errors);
    WRONG("features2_no_stype", ValidationErrorsOnThisThread() > errors);
    bool a = Executes(256u, false);               // a: true: the whole 32 bits, 0x00000100, are not 0
    CHECK(a);
    WRONG("low_bit_only", !a);
    bool b = Executes(0u, true);                  // b: true: 0, inverted
    CHECK(b);
    WRONG("inverted_ignored", !b);
    bool c = Executes(1u, true);                  // c: false: not 0, inverted
    CHECK(!c);
    WRONG("inverted_ignored", c);
}

TRACE(byhand_step7)
{
    CHECK(Executes(1u, false) && Executes(0xFFFFFFFFu, false) && !Executes(0u, false));   // the further cases
    CHECK(256u == 0x00000100u && (256u & 0xFFu) == 0u && (256u & 1u) == 0u);   // 256's lowest byte and lowest bit are 0
}

TRACE(step8)
{
    const VkBufferUsageFlags both = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    std::vector<std::string> last = ValidatePredicate(both, 16u, 12u);
                                                  // last: empty: bytes 12 to 15, the last 4 of 16
    CHECK(last.empty());
    WRONG("end_strict", last.size() == 1u && Ends(last[0], V01983));
    std::vector<std::string> odd = ValidatePredicate(both, 16u, 2u);
                                                  // odd: 1 problem, "an offset of 2, not a multiple of 4 "
                                                  //   "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"
    CHECK(odd.size() == 1u && odd[0] == std::string("an offset of 2, not a multiple of 4 ") + V01984);
    std::vector<std::string> all = ValidatePredicate(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16u, 18u, true);
                                                  // all: 4 problems, ending 01982, 01984, 01983 and 00825
    CHECK(all.size() == 4u && Ends(all[0], V01982) && Ends(all[1], V01984) && Ends(all[2], V01983) && Ends(all[3], V00825));
    WRONG("stops_at_first", all.size() == 1u && Ends(all[0], V01982));
}

TRACE(byhand_step8)
{
    const VkBufferUsageFlags both = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    const VkBufferUsageFlags conditionOnly = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT;
    // the table's rows
    CHECK(ValidatePredicate(both, 16u, 0u).empty());
    std::vector<std::string> storage = ValidatePredicate(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16u, 0u);
    CHECK(storage.size() == 1u && Ends(storage[0], V01982));
    std::vector<std::string> at16 = ValidatePredicate(both, 16u, 16u);
    CHECK(at16.size() == 1u && Ends(at16[0], V01983));
    std::vector<std::string> at13 = ValidatePredicate(both, 16u, 13u);
    CHECK(at13.size() == 2u && Ends(at13[0], V01984) && Ends(at13[1], V01983));
    std::vector<std::string> at100 = ValidatePredicate(both, 16u, 100u);
    CHECK(at100.size() == 1u && Ends(at100[0], V01983));
    WRONG("room_no_past_test", at100.empty());
    CHECK(ValidatePredicate(conditionOnly, 16u, 0u).empty());
    WRONG("copy_usage_always", ValidatePredicate(conditionOnly, 16u, 0u).size() == 1u);
    std::vector<std::string> copied = ValidatePredicate(conditionOnly, 16u, 0u, true);
    CHECK(copied.size() == 1u && Ends(copied[0], V00825) && Starts(copied[0], "the buffer was made without"));
    CHECK(ValidatePredicate(both, 16u, 0u, true).empty());
    CHECK(ValidatePredicate(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16u, 18u).size() == 3u);
    // the wrap: 16 - 100 on 64-bit unsigned numbers
    const VkDeviceSize size = 16u, offset = 100u;
    CHECK(size - offset == 18446744073709551532ull && size - offset >= 4u);
}

TRACE(step9)
{
    auto plain = FRG::Test::MakeKit();   //~
    auto kit = MakeConditionalKit();   //~
    Buffer predicate = FRG::Test::MakeBuffer(*kit, 8u, VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT, MemoryUsage::HostVisible);   //~
    const uint64_t errors = ValidationErrorsOnThisThread();   //~
    Result<ConditionalRendering> none = ConditionalRendering::Load(plain->gpu.device);
                                                  // none: an error, FeatureUnsupported
    CHECK(!none.HasValue() && none.GetError().Code() == ErrorCode::FeatureUnsupported);
    WRONG("load_no_check", none.HasValue());
    Result<ConditionalRendering> c = ConditionalRendering::Load(kit->gpu.device);
                                                  // c: a value, holding both commands
    CHECK(c.HasValue());
    const uint32_t values[2] = {0u, 1u};
    std::memcpy(predicate.MappedData(), values, 8u);   // the predicate: 0 at offset 0, 1 at offset 4
    std::vector<uint32_t> px = DrawAndCount(*kit, [](VkCommandBuffer) {}, [&](VkCommandBuffer cmd, const std::function<void()>&) {
        vkCmdDraw(cmd, 6u, 1u, 0u, 0u);               // square 0: no condition
        c->Begin(cmd, predicate.Handle(), 0u);        // a condition on the 0
        vkCmdDraw(cmd, 6u, 1u, 0u, 1u);               // square 1
        c->End(cmd);
        c->Begin(cmd, predicate.Handle(), 4u);        // a condition on the 1
        vkCmdDraw(cmd, 6u, 1u, 0u, 2u);               // square 2
        c->End(cmd);
        c->Begin(cmd, predicate.Handle(), 0u, true);  // a condition on the 0, inverted
        vkCmdDraw(cmd, 6u, 1u, 0u, 3u);               // square 3
        c->End(cmd);
    });                                               // px, squares 0 to 3: 64, 0, 64, 64 pixels
    CHECK(px[0] == 64u && px[1] == 0u && px[2] == 64u && px[3] == 64u);
    CHECK(ValidationErrorsOnThisThread() == errors);
    WRONG("begin_inverted_ignored", px[0] == 64u && px[1] == 0u && px[2] == 64u && px[3] == 0u);
    WRONG("begin_offset_0", px[0] == 64u && px[1] == 0u && px[2] == 0u && px[3] == 64u);
}

TRACE(byhand_step9)
{
    int reported = 0;
    SetAssertHandler([&](const AssertionInfo&) { ++reported; });   // a handler that returns, as a test's does
    ConditionalRendering empty;                   // not made by Load: two null pointers
    empty.Begin(VK_NULL_HANDLE, VK_NULL_HANDLE, 0u);
    empty.End(VK_NULL_HANDLE);
    CHECK(reported == 2);                         // each reported once, and nothing called: the program goes on
    SetAssertHandler(nullptr);
}

TRACE(step10)
{
    auto kit = MakeConditionalKit();   //~
    auto c = ConditionalRendering::Load(kit->gpu.device);   //~
    Buffer predicate = FRG::Test::MakeBuffer(*kit, 8u, VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);   //~
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};   //~
    qi.queryType = VK_QUERY_TYPE_OCCLUSION;   //~
    qi.queryCount = 2u;   //~
    VkQueryPool pool = VK_NULL_HANDLE;   //~
    vkCreateQueryPool(kit->gpu.device.Handle(), &qi, nullptr, &pool);   //~
    const uint64_t errors = ValidationErrorsOnThisThread();   //~
    std::memset(predicate.MappedData(), 0xEE, 8u);  // the predicate: 8 bytes of 0xEE
    std::vector<uint32_t> px = DrawAndCount(*kit,
        [&](VkCommandBuffer cmd) { vkCmdResetQueryPool(cmd, pool, 0u, 2u); },
        [&](VkCommandBuffer cmd, const std::function<void()>& again) {
            vkCmdBeginQuery(cmd, pool, 0u, 0u);
            vkCmdDraw(cmd, 6u, 1u, 0u, 0u);           // box 0, square 0: in the target
            vkCmdEndQuery(cmd, pool, 0u);
            vkCmdBeginQuery(cmd, pool, 1u, 0u);
            vkCmdDraw(cmd, 6u, 1u, 0u, 16u);          // box 1, square 16: below the target
            vkCmdEndQuery(cmd, pool, 1u);
            vkCmdEndRendering(cmd);
            RecordPredicateFromOcclusion(cmd, pool, 0u, predicate.Handle(), 0u);
            RecordPredicateFromOcclusion(cmd, pool, 1u, predicate.Handle(), 4u);
            again();                                  // the rendering begun again, keeping its pixels
            c->Begin(cmd, predicate.Handle(), 0u);
            vkCmdDraw(cmd, 6u, 1u, 0u, 5u);           // box 0's object, square 5
            c->End(cmd);
            c->Begin(cmd, predicate.Handle(), 4u);
            vkCmdDraw(cmd, 6u, 1u, 0u, 6u);           // box 1's object, square 6
            c->End(cmd);
        });                                           // px[5]: 64 pixels; px[6]: 0
    uint32_t written[2];
    std::memcpy(written, predicate.MappedData(), 8u);  // written: 64 and 0, each box's samples
    CHECK(written[0] == 64u && written[1] == 0u);
    CHECK(px[0] == 64u && px[5] == 64u && px[6] == 0u);
    CHECK(ValidationErrorsOnThisThread() == errors);
    WRONG("copy_offset_0", written[0] == 0u && written[1] == 0xEEEEEEEEu && px[5] == 0u && px[6] == 64u);
    WRONG("copy_64bit", written[0] == 64u && written[1] == 0u && px[5] == 64u && px[6] == 0u &&
                            ValidationErrorsOnThisThread() == errors + 1u);
    vkDestroyQueryPool(kit->gpu.device.Handle(), pool, nullptr);   //~
}

TRACE(byhand_step10)
{
    CHECK(0xEEEEEEEEu == 4008636142u);   // four 0xEE bytes, read as one 32-bit value
    CHECK(8u * 8u == 64u);               // a box's square: 8 by 8 pixels, one sample each
}
