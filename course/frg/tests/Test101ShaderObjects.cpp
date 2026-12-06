/**
 * @file    Test101ShaderObjects.cpp
 * @brief   Lesson 101. What the device supports, the parts and links of a set of shaders, the rules of a link, and a
 *          triangle drawn by shader objects with every state recorded.
 */
#include "GpuKit.hpp"
#include "Test100Spirv.hpp"
#include "TestSupport.hpp"
#include <Resources/Image.hpp>
#include <Shaders/ShaderObjects.hpp>

#include <array>
#include <cstring>
#include <functional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

TEST_SUITE("L101")
{

namespace
{
bool Says(const std::vector<std::string>& problems, const char* text)
{
    for (const std::string& p : problems)
        if (p.find(text) != std::string::npos) return true;
    return false;
}

const VkGraphicsPipelineLibraryFlagsEXT kInput = VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT;
const VkGraphicsPipelineLibraryFlagsEXT kVertex = VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT;
const VkGraphicsPipelineLibraryFlagsEXT kFragment = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT;
const VkGraphicsPipelineLibraryFlagsEXT kOutput = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT;

bool CanUseShaderObjects()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    return QueryShaderObjects(gpu.device.PhysicalHandle()).shaderObject;
}

std::unique_ptr<FRG::Test::Kit> MakeShaderObjectKit()
{
    static VkPhysicalDeviceShaderObjectFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};
    features.shaderObject = VK_TRUE;
    return FRG::Test::MakeKit([](DeviceBuilder& b) {
        b.AddRequiredExtension(VK_EXT_SHADER_OBJECT_EXTENSION_NAME).AddExtensionStruct(&features);
    });
}

struct Push
{
    float offset[2];
    float mirror;
    float depth;
    uint32_t id;
};

VkShaderModule Module(VkDevice d, std::span<const uint32_t> words)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = words.size() * 4u;
    ci.pCode = words.data();
    VkShaderModule m = VK_NULL_HANDLE;
    REQUIRE(vkCreateShaderModule(d, &ci, nullptr, &m) == VK_SUCCESS);
    return m;
}

const uint32_t kWidth = 64u, kHeight = 32u;   // not square: a viewport with its sides swapped draws other pixels

/// A 64 x 32 colour target; a descriptor set layout (one uniform buffer the shaders never read) and the push constant
/// range, in a pipeline layout for vkCmdPushConstants and for a pipeline; Count records a rendering into the target and
/// returns the pixels of Lesson 100's triangle A (id 0).
struct Target
{
    FRG::Test::Kit& kit;
    VkDevice d;
    VkImage image{VK_NULL_HANDLE};
    VkDeviceMemory memory{VK_NULL_HANDLE};
    VkImageView view{VK_NULL_HANDLE};
    VkDescriptorSetLayout setLayout{VK_NULL_HANDLE};
    VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push)};
    VkPipelineLayout layout{VK_NULL_HANDLE};

    explicit Target(FRG::Test::Kit& k) : kit(k), d(k.gpu.device.Handle())
    {
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = VK_FORMAT_R8G8B8A8_UNORM;
        ii.extent = {kWidth, kHeight, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        REQUIRE(vkCreateImage(d, &ii, nullptr, &image) == VK_SUCCESS);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(d, image, &r);
        uint32_t type = 0u;
        while (!((r.memoryTypeBits >> type) & 1u)) ++type;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = type;
        REQUIRE(vkAllocateMemory(d, &ai, nullptr, &memory) == VK_SUCCESS);
        REQUIRE(vkBindImageMemory(d, image, memory, 0u) == VK_SUCCESS);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = ii.format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        REQUIRE(vkCreateImageView(d, &vi, nullptr, &view) == VK_SUCCESS);
        const VkDescriptorSetLayoutBinding binding{0u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1u, VK_SHADER_STAGE_VERTEX_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo si{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        si.bindingCount = 1u;
        si.pBindings = &binding;
        REQUIRE(vkCreateDescriptorSetLayout(d, &si, nullptr, &setLayout) == VK_SUCCESS);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        pli.pushConstantRangeCount = 1u;
        pli.pPushConstantRanges = &range;
        REQUIRE(vkCreatePipelineLayout(d, &pli, nullptr, &layout) == VK_SUCCESS);
    }
    ~Target()
    {
        vkDestroyPipelineLayout(d, layout, nullptr);
        vkDestroyDescriptorSetLayout(d, setLayout, nullptr);
        vkDestroyImageView(d, view, nullptr);
        vkDestroyImage(d, image, nullptr);
        vkFreeMemory(d, memory, nullptr);
    }
    Target(const Target&) = delete;
    Target& operator=(const Target&) = delete;

    /// @p bind binds the shaders and sets the state; then triangle A is pushed and drawn.
    uint32_t Count(const std::function<void(VkCommandBuffer)>& bind)
    {
        Buffer pixels = FRG::Test::MakeBuffer(kit, kWidth * kHeight * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(kit, [&](VkCommandBuffer cmd) {
            TransitionImage(cmd, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
            ca.imageView = view;
            ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
            info.renderArea = {{0, 0}, {kWidth, kHeight}};
            info.layerCount = 1u;
            info.colorAttachmentCount = 1u;
            info.pColorAttachments = &ca;
            vkCmdBeginRendering(cmd, &info);
            bind(cmd);
            const Push p{{-0.5f, 0.0f}, 1.0f, 0.5f, 0u};
            vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof p, &p);
            vkCmdDraw(cmd, 3u, 1u, 0u, 0u);
            vkCmdEndRendering(cmd);
            TransitionImage(cmd, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            region.imageExtent = {kWidth, kHeight, 1u};
            vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, pixels.Handle(), 1u, &region);
            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
        });
        uint32_t lit = 0u;
        const auto* texels = static_cast<const uint8_t*>(pixels.MappedData());
        for (uint32_t t = 0; t < kWidth * kHeight; ++t) lit += texels[4u * t] == 1u ? 1u : 0u;
        return lit;
    }
};

/// Triangle A drawn by a pipeline of the same two shaders, every state fixed in it: the viewport and scissor the whole
/// target, nothing culled, no depth test, blending off.
uint32_t DrawAByPipeline(Target& target)
{
    const VkDevice d = target.d;
    const VkShaderModule vs = Module(d, test100::k_tri_vert), fs = Module(d, test100::k_id_frag);
    const VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    const VkViewport vp{0.0f, 0.0f, float(kWidth), float(kHeight), 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {kWidth, kHeight}};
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
    const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &format;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = 2u;
    gp.pStages = stages;
    gp.pVertexInputState = &vin;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pColorBlendState = &cb;
    gp.layout = target.layout;
    VkPipeline pipeline = VK_NULL_HANDLE;
    const VkResult made = vkCreateGraphicsPipelines(d, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
    vkDestroyShaderModule(d, vs, nullptr);
    vkDestroyShaderModule(d, fs, nullptr);
    REQUIRE(made == VK_SUCCESS);
    const uint32_t lit = target.Count([&](VkCommandBuffer cmd) { vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline); });
    vkDestroyPipeline(d, pipeline, nullptr);
    return lit;
}

/// Lesson 100's triangle A (id 0) drawn by a pair of shader objects, linked or not, made with the target's set layout
/// and push constant range; every state recorded by RecordState with the cull mode off and no depth test.
uint32_t DrawA(Target& target, const ShaderObjects& objects, bool linked)
{
    Result<ShaderPair> pair = objects.CreatePair(target.d, test100::k_tri_vert, test100::k_id_frag, std::span(&target.range, 1u),
                                                 std::span(&target.setLayout, 1u), linked);
    REQUIRE_MESSAGE(pair, (pair ? "" : pair.GetError().Detail()));
    const uint32_t lit = target.Count([&](VkCommandBuffer cmd) {
        objects.Bind(cmd, *pair);
        DrawState state;
        state.cullMode = VK_CULL_MODE_NONE;
        state.depthTest = state.depthWrite = false;
        objects.RecordState(cmd, {kWidth, kHeight}, state);
    });
    objects.Destroy(target.d, *pair);
    return lit;
}
} // namespace

FRG_TEST("The support is what Vulkan reports for it",
         "Lesson 101 measured the course's GPU with shader objects, pipeline libraries and fast linking; a device "
         "without an extension must say so, and its feature structure must not be asked for.",
         "Each extension asked for by name; each feature structure in the pNext chain only with its extension; the "
         "fast-linking property only with the library extension.")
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
        bool objects = false, library = false;
        for (const VkExtensionProperties& e : ext)
        {
            objects = objects || std::strcmp(e.extensionName, VK_EXT_SHADER_OBJECT_EXTENSION_NAME) == 0;
            library = library || std::strcmp(e.extensionName, VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME) == 0;
        }
        const ShaderObjectSupport s = QueryShaderObjects(p);
        CHECK(s.shaderObjectExtension == objects);
        CHECK(s.libraryExtension == library);
        if (objects)
        {
            VkPhysicalDeviceShaderObjectFeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
            vkGetPhysicalDeviceFeatures2(p, &f2);
            CHECK(s.shaderObject == (f.shaderObject == VK_TRUE));
        }
        else
            CHECK_FALSE(s.shaderObject);
        if (library)
        {
            VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT};
            VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
            vkGetPhysicalDeviceFeatures2(p, &f2);
            VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_PROPERTIES_EXT};
            VkPhysicalDeviceProperties2 q2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &q};
            vkGetPhysicalDeviceProperties2(p, &q2);
            CHECK(s.graphicsPipelineLibrary == (f.graphicsPipelineLibrary == VK_TRUE));
            CHECK(s.fastLinking == (q.graphicsPipelineLibraryFastLinking == VK_TRUE));
        }
        else
            CHECK_FALSE((s.graphicsPipelineLibrary || s.fastLinking));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Libraries cost one part a shader and one link a combination",
         "Lesson 101 built 8 parts and linked 9 pipelines from three vertex and three fragment shaders: built whole, the "
         "same 9 pipelines would each have compiled their two shaders again.",
         "Parts: one vertex input, plus each vertex shader, fragment shader and output; links and whole pipelines: their "
         "product; nothing when any count is 0.")
{
    const LibraryPlan a = PlanLibraries(3u, 3u, 1u);
    CHECK(a.parts == 8u);
    CHECK(a.links == 9u);
    CHECK(a.wholePipelines == 9u);
    const LibraryPlan b = PlanLibraries(10u, 20u, 2u);
    CHECK(b.parts == 33u);
    CHECK(b.links == 400u);
    const LibraryPlan none = PlanLibraries(4u, 0u, 1u);
    CHECK(none.parts == 0u);
    CHECK(none.links == 0u);
    CHECK(none.wholePipelines == 0u);
}

FRG_TEST("A link needs each of the four parts once, and retained information to optimise",
         "Lesson 101 measured a link without its fragment output part reported only by the layer (08909), the driver "
         "returning VK_SUCCESS when the call was let through, and 06609 for an optimised link of parts made without the "
         "retained information.",
         "Each part's bit counted across the libraries, a library may hold several; LTO without retained info is 06609.")
{
    const std::array<VkGraphicsPipelineLibraryFlagsEXT, 4> four{kInput, kVertex, kFragment, kOutput};
    CHECK(ValidateLibraryLink(four, false, false).empty());
    CHECK(ValidateLibraryLink(four, true, true).empty());
    const std::array<VkGraphicsPipelineLibraryFlagsEXT, 2> two{kInput | kVertex, kFragment | kOutput};
    CHECK(ValidateLibraryLink(two, false, false).empty());
    const std::array<VkGraphicsPipelineLibraryFlagsEXT, 3> noOutput{kInput, kVertex, kFragment};
    const std::vector<std::string> missing = ValidateLibraryLink(noOutput, false, false);
    REQUIRE(missing.size() == 1u);
    CHECK(Says(missing, "fragment output interface"));
    const std::array<VkGraphicsPipelineLibraryFlagsEXT, 5> twice{kInput, kVertex, kFragment, kOutput, kVertex};
    CHECK(Says(ValidateLibraryLink(twice, false, false), "pre-rasterization shaders"));
    CHECK(Says(ValidateLibraryLink(four, true, false), "06609"));
    CHECK(ValidateLibraryLink({}, true, false).size() == 5u);
}

FRG_TEST("A device made without the extension has no shader object commands to load",
         "The commands belong to VK_EXT_shader_object: a device made without it gives null for them.",
         "vkGetDeviceProcAddr for each of the thirteen; any null is FeatureUnsupported.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        Result<ShaderObjects> s = ShaderObjects::Load(gpu.device);
        REQUIRE_FALSE(s);
        CHECK(s.GetError().Code() == ErrorCode::FeatureUnsupported);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Shader objects draw the triangle a pipeline draws, with every state recorded",
         "Lesson 101 measured triangle A drawn by a pipeline and by linked and unlinked shader objects, 200 pixels each, "
         "and the layer naming sixteen of the states a draw with shader objects lacks, silent on the front face. Here the "
         "target is 64 x 32, so a viewport with its sides swapped draws other pixels than the pipeline.",
         "CreatePair with the set layouts and push constant ranges given; Bind with the unused stages bound to nothing; "
         "RecordState: every state, Lesson 100's six among them, the viewport and scissor the extent given.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanUseShaderObjects(), "the GPU lacks shader objects");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeShaderObjectKit();
        Result<ShaderObjects> objects = ShaderObjects::Load(kit->gpu.device);
        REQUIRE_MESSAGE(objects, (objects ? "" : objects.GetError().Detail()));
        Target target(*kit);
        const uint32_t pipeline = DrawAByPipeline(target);
        const uint32_t linked = DrawA(target, *objects, true);
        const uint32_t apart = DrawA(target, *objects, false);
        CHECK_MESSAGE(pipeline > 50u, "the pipeline drew " << pipeline << " pixels of the triangle");
        CHECK_MESSAGE(linked == pipeline, "linked shader objects drew " << linked << " pixels, the pipeline " << pipeline);
        CHECK_MESSAGE(apart == pipeline, "unlinked shader objects drew " << apart << " pixels, the pipeline " << pipeline);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Shader objects draw on a device made with each of depth clamp, alpha to one, tessellation and geometry shaders it offers",
         "Lesson 101 measured each of these features adding a state a draw needs: 07620 without "
         "vkCmdSetDepthClampEnableEXT, 07625 without vkCmdSetAlphaToOneEnableEXT, and 08685 to 08687 with the "
         "tessellation and geometry stages never bound. The device gets each the GPU offers, so a GPU without one, as "
         "an AMD Radeon RX 9070 XT is without alphaToOne, runs the test with the others.",
         "Load keeps Device::EnabledFeatures' depthClamp and alphaToOne; RecordState sets the two when the device has "
         "them; Bind binds the tessellation and geometry stages to nothing.")
{
    FRG_REQUIRE_GPU();
    VkPhysicalDeviceFeatures offered{};
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        vkGetPhysicalDeviceFeatures(gpu.device.PhysicalHandle(), &offered);
    }
    FRG_REQUIRE_GPU_SUPPORT(CanUseShaderObjects(), "the GPU lacks shader objects");
    const FRG::Test::ValidationWatch watch;
    {
        static VkPhysicalDeviceShaderObjectFeaturesEXT so{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};
        so.shaderObject = VK_TRUE;
        static VkPhysicalDeviceFeatures2 stages{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        stages.features.tessellationShader = offered.tessellationShader;
        stages.features.geometryShader = offered.geometryShader;
        const bool clamp = offered.depthClamp == VK_TRUE, alphaToOne = offered.alphaToOne == VK_TRUE;
        auto kit = FRG::Test::MakeKit([clamp, alphaToOne](DeviceBuilder& b) {
            b.AddRequiredExtension(VK_EXT_SHADER_OBJECT_EXTENSION_NAME).AddExtensionStruct(&so).AddExtensionStruct(&stages);
            b.SetDepthClamp(clamp).SetAlphaToOne(alphaToOne);
        });
        REQUIRE((kit->gpu.device.EnabledFeatures().depthClamp == VK_TRUE) == clamp);
        REQUIRE((kit->gpu.device.EnabledFeatures().alphaToOne == VK_TRUE) == alphaToOne);
        Result<ShaderObjects> objects = ShaderObjects::Load(kit->gpu.device);
        REQUIRE_MESSAGE(objects, (objects ? "" : objects.GetError().Detail()));
        Target target(*kit);
        const uint32_t pipeline = DrawAByPipeline(target);
        const uint32_t linked = DrawA(target, *objects, true);
        CHECK_MESSAGE(linked == pipeline, "linked shader objects drew " << linked << " pixels, the pipeline " << pipeline);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
