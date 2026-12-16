// Lesson 101's traces, each with a check for every state its comments claim (frgtools/traces.py 101 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Shaders/ShaderObjects.cpp), which is linked first, so the answer's
// definitions are what runs.
// Steps 7, 9 and 10 run on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance, Device, CommandPool and ImmediateSubmit. The messenger is the engine's, given a
// callback that keeps every message: it returns VK_FALSE, so a call the layer reports goes on to the driver, as in an
// app. The shaders are the tests' (frg/tests/Test100Spirv.hpp: Lesson 100's triangle, coloured by its id), and Step
// 10 draws triangle A of the tests (offset -0.5, 0; id 0) into a 64 by 32 target, as Test101ShaderObjects.cpp does.
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Pipelines/DynamicState.hpp>
#include <Resources/Image.hpp>
#include <Shaders/ShaderObjects.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"
#include "C:/home/you/gpud-course/frg/tests/Test100Spirv.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Commands;
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Pipelines;
using namespace FRG::Resources;
using namespace FRG::Shaders;

namespace
{
[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

std::vector<std::string>& Said()   // every message the layer gave, in order
{
    static std::vector<std::string> said;
    return said;
}
bool Saw(const char* vuid)
{
    for (const std::string& m : Said())
        if (m.find(vuid) != std::string::npos) return true;
    return false;
}

// The course's GPU through the engine: one instance with validation; `plain`, a device made without the shader object
// extension, and `device`, one made with it and its feature; a command pool on the second. Never destroyed: the
// process ends after the traces.
struct Gpu
{
    Instance instance;
    Device plain;
    Device device;
    std::optional<CommandPool> pool;
};
Gpu& G()
{
    static VkPhysicalDeviceShaderObjectFeaturesEXT feature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};
    static Gpu* g = [] {
        feature.shaderObject = VK_TRUE;
        auto instance = InstanceBuilder()
                            .SetApplicationName("lesson 101 traces")
                            .SetValidation(true)
                            .SetDebugCallback([](MessageSeverity, const char* m) { Said().push_back(m ? m : ""); })
                            .Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto plain = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!plain) Stop("no plain device", plain.GetError().Detail());
        auto device = DeviceBuilder()
                          .SetPresentRequired(false)
                          .AddRequiredExtension(VK_EXT_SHADER_OBJECT_EXTENSION_NAME)
                          .AddExtensionStruct(&feature)
                          .Build(*instance);
        if (!device) Stop("no device", device.GetError().Detail());
        auto* p = new Gpu{std::move(instance).Value(), std::move(plain).Value(), std::move(device).Value(), {}};
        CommandPoolDesc desc;
        desc.queueFamily = p->device.GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(p->device, desc);
        if (!pool) Stop("no pool", pool.GetError().Detail());
        p->pool.emplace(std::move(pool).Value());
        return p;
    }();
    return *g;
}

struct Push   // the tests' push constant block: offset, mirror, depth, id
{
    float offset[2];
    float mirror;
    float depth;
    uint32_t id;
};
const VkPushConstantRange kRange{VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push)};

// The 06609 sentence, its VUID in brackets (written in pieces here only to keep the bracketed VUID out of this file's
// text as one string).
const std::string kLto = std::string("link-time optimisation of libraries made without "
                                     "VK_PIPELINE_CREATE_RETAIN_LINK_TIME_OPTIMIZATION_INFO_BIT_EXT ") +
                         "(" + "VUID-VkGraphicsPipelineCreateInfo-flags-" + "06609" + ")";

uint32_t MemoryType(VkPhysicalDevice physical, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties m;
    vkGetPhysicalDeviceMemoryProperties(physical, &m);
    for (uint32_t t = 0u; t < m.memoryTypeCount; ++t)
        if (((bits >> t) & 1u) && (m.memoryTypes[t].propertyFlags & want) == want) return t;
    Stop("no memory type", "");
}

// A 64 by 32 colour target, a host-visible buffer to read it back, and a pipeline layout with the push constant range
// (vkCmdPushConstants takes a layout). Begin clears the target inside a rendering; PushA pushes triangle A; End copies
// the target out; Lit counts the pixels of triangle A: red 1 (its id 0, plus 1).
struct Target
{
    VkDevice d{};
    VkImage image{};
    VkDeviceMemory imageMemory{};
    VkImageView view{};
    VkBuffer buffer{};
    VkDeviceMemory bufferMemory{};
    VkPipelineLayout layout{};
    static constexpr uint32_t W = 64u, H = 32u;

    explicit Target(const Device& device) : d(device.Handle())
    {
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = VK_FORMAT_R8G8B8A8_UNORM;
        ii.extent = {W, H, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        vkCreateImage(d, &ii, nullptr, &image);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(d, image, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = MemoryType(device.PhysicalHandle(), r.memoryTypeBits, 0u);
        vkAllocateMemory(d, &ai, nullptr, &imageMemory);
        vkBindImageMemory(d, image, imageMemory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = ii.format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCreateImageView(d, &vi, nullptr, &view);
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = W * H * 4u;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCreateBuffer(d, &bi, nullptr, &buffer);
        vkGetBufferMemoryRequirements(d, buffer, &r);
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = MemoryType(device.PhysicalHandle(), r.memoryTypeBits,
                                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(d, &ai, nullptr, &bufferMemory);
        vkBindBufferMemory(d, buffer, bufferMemory, 0u);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.pushConstantRangeCount = 1u;
        pli.pPushConstantRanges = &kRange;
        vkCreatePipelineLayout(d, &pli, nullptr, &layout);
    }

    void Begin(VkCommandBuffer cmd) const
    {
        TransitionImage(cmd, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = view;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo info{VK_STRUCTURE_TYPE_RENDERING_INFO};
        info.renderArea = {{0, 0}, {W, H}};
        info.layerCount = 1u;
        info.colorAttachmentCount = 1u;
        info.pColorAttachments = &ca;
        vkCmdBeginRendering(cmd, &info);
    }
    void PushA(VkCommandBuffer cmd) const
    {
        const Push p{{-0.5f, 0.0f}, 1.0f, 0.5f, 0u};
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof p, &p);
    }
    void End(VkCommandBuffer cmd) const
    {
        vkCmdEndRendering(cmd);
        TransitionImage(cmd, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {W, H, 1u};
        vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer, 1u, &region);
        VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u,
                             nullptr);
    }
    uint32_t Lit() const
    {
        void* mapped = nullptr;
        vkMapMemory(d, bufferMemory, 0u, VK_WHOLE_SIZE, 0u, &mapped);
        uint32_t lit = 0u;
        const auto* texels = static_cast<const uint8_t*>(mapped);
        for (uint32_t t = 0; t < W * H; ++t) lit += texels[4u * t] == 1u ? 1u : 0u;
        vkUnmapMemory(d, bufferMemory);
        return lit;
    }
};
} // namespace

// ---- Step 7

TRACE(step7)
{
    Device& device = G().plain;                                                       //~
    ShaderObjectSupport s = QueryShaderObjects(device.PhysicalHandle());
    // s.shaderObjectExtension, s.shaderObject: true
    // s.libraryExtension, s.graphicsPipelineLibrary, s.fastLinking: true
    CHECK(s.shaderObjectExtension && s.shaderObject);
    CHECK(s.libraryExtension && s.graphicsPipelineLibrary && s.fastLinking);
    WRONG("objects_never_found", !s.shaderObjectExtension && !s.shaderObject && s.libraryExtension && s.graphicsPipelineLibrary);
    WRONG("library_never_read", s.libraryExtension && !s.graphicsPipelineLibrary && s.fastLinking);
    WRONG("always_chained", s.shaderObject && s.graphicsPipelineLibrary && s.fastLinking);   // nothing changes here
    WRONG("fast_from_feature", s.shaderObject && s.graphicsPipelineLibrary && s.fastLinking);
}

// ---- Step 8

TRACE(step8)
{
    const VkGraphicsPipelineLibraryFlagsEXT input = VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT;   //~
    const VkGraphicsPipelineLibraryFlagsEXT vertex = VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT; //~
    const VkGraphicsPipelineLibraryFlagsEXT fragment = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT;       //~
    const VkGraphicsPipelineLibraryFlagsEXT output = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT; //~
    LibraryPlan plan = PlanLibraries(3u, 3u, 1u);   // plan: parts 8, links 9, wholePipelines 9
    CHECK(plan.parts == 8u && plan.links == 9u && plan.wholePipelines == 9u);
    WRONG("input_per_vertex", plan.parts == 10u);
    WRONG("links_summed", plan.links == 7u);
    std::vector<VkGraphicsPipelineLibraryFlagsEXT> parts = {input, vertex, fragment, output};
    std::vector<std::string> p = ValidateLibraryLink(parts, false, false);   // p: empty
    CHECK(p.empty());
    parts.pop_back();                               // the output part left out
    p = ValidateLibraryLink(parts, false, false);   // p: "no library holds the fragment output interface part"
    CHECK(p == std::vector<std::string>{"no library holds the fragment output interface part"});
    WRONG("missing_not_reported", p.empty());
}

TRACE(byhand_step8)
{
    const VkGraphicsPipelineLibraryFlagsEXT input = VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT;
    const VkGraphicsPipelineLibraryFlagsEXT vertex = VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT;
    const VkGraphicsPipelineLibraryFlagsEXT fragment = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT;
    const VkGraphicsPipelineLibraryFlagsEXT output = VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT;
    // the table: (10, 20, 2) and (4, 0, 1)
    const LibraryPlan b = PlanLibraries(10u, 20u, 2u);
    CHECK(b.parts == 33u && b.links == 400u && b.wholePipelines == 400u);
    const LibraryPlan none = PlanLibraries(4u, 0u, 1u);
    CHECK(none.parts == 0u && none.links == 0u && none.wholePipelines == 0u);
    WRONG("zero_not_checked", none.parts == 6u && none.links == 0u);
    // By hand: Step 4's 3, 3, 1 with a vertex input part per vertex shader, and with the links summed
    CHECK(2u * 3u + 3u + 1u == 10u && 3u + 3u + 1u == 7u);
    // the table: two libraries of two parts each
    const std::vector<VkGraphicsPipelineLibraryFlagsEXT> two = {input | vertex, fragment | output};
    CHECK(ValidateLibraryLink(two, false, false).empty());
    WRONG("one_library_a_part", ValidateLibraryLink(two, false, false).size() == 4u);
    // the table: the four, and the pre-rasterization shaders a second time
    const std::vector<VkGraphicsPipelineLibraryFlagsEXT> twice = {input, vertex, fragment, output, vertex};
    CHECK(ValidateLibraryLink(twice, false, false) ==
          std::vector<std::string>{"2 libraries hold the pre-rasterization shaders part"});
    WRONG("twice_not_reported", ValidateLibraryLink(twice, false, false).empty());
    // the table: the four, optimisation asked for, the parts made with and without the retained information
    const std::vector<VkGraphicsPipelineLibraryFlagsEXT> four = {input, vertex, fragment, output};
    CHECK(ValidateLibraryLink(four, true, true).empty());
    CHECK(ValidateLibraryLink(four, true, false) == std::vector<std::string>{kLto});
    WRONG("lto_not_checked", ValidateLibraryLink(four, true, false).empty());
    // the table: no libraries at all, optimisation asked for without the information: five, the four parts first
    const std::vector<std::string> five = ValidateLibraryLink({}, true, false);
    CHECK(five.size() == 5u && five[0] == "no library holds the vertex input interface part" &&
          five[1] == "no library holds the pre-rasterization shaders part" &&
          five[2] == "no library holds the fragment shader part" &&
          five[3] == "no library holds the fragment output interface part" && five[4] == kLto);
    WRONG("lto_first", five[0].find("06609") != std::string::npos);
}

// ---- Step 9

TRACE(step9)
{
    Device& plain = G().plain;                                                          //~
    Device& device = G().device;                                                        //~
    const std::span<const uint32_t> vertex = test100::k_tri_vert;                       //~
    const std::span<const uint32_t> fragment = test100::k_id_frag;                      //~
    const std::span<const VkPushConstantRange> ranges{&kRange, 1u};                     //~
    Said().clear();                                                                     //~
    Result<ShaderObjects> none = ShaderObjects::Load(plain);      // none: an error, FeatureUnsupported
    CHECK(!none && none.GetError().Code() == ErrorCode::FeatureUnsupported);
    WRONG("load_no_check", bool(none));
    Result<ShaderObjects> objects = ShaderObjects::Load(device);  // objects: the thirteen commands found
    CHECK(bool(objects));
    Result<ShaderPair> pair = objects->CreatePair(device.Handle(), vertex, fragment, ranges, {}, true);
                                                                  // pair->vertex, pair->fragment: two shader objects
    CHECK(bool(pair) && pair->vertex != VK_NULL_HANDLE && pair->fragment != VK_NULL_HANDLE && pair->vertex != pair->fragment);
    WRONG("no_next_stage", Saw("VUID-vkCreateShadersEXT-pCreateInfos-08409"));
    WRONG("no_push_constants", Saw("VUID-VkShaderCreateInfoEXT-codeType-10064"));
    objects->Destroy(device.Handle(), *pair);                     // the layer said nothing, here or before
    CHECK(Said().empty());
}

TRACE(byhand_step9)
{
    // the code size: the tests' vertex shader is 534 words, 2136 bytes; 534 is no multiple of 4
    CHECK(std::size(test100::k_tri_vert) == 534u && 534u % 4u != 0u);
    CHECK(std::span<const uint32_t>(test100::k_tri_vert).size_bytes() == 2136u);
}

// ---- Step 10

TRACE(step10)
{
    Device& device = G().device;                                                        //~
    Result<ShaderObjects> objects = ShaderObjects::Load(device);                        //~
    const std::span<const VkPushConstantRange> ranges{&kRange, 1u};                     //~
    Result<ShaderPair> pair = objects->CreatePair(device.Handle(), test100::k_tri_vert, test100::k_id_frag, ranges, {}, true); //~
    Target target(device);                                                              //~
    Said().clear();                                                                     //~
    auto ran = ImmediateSubmit(device, *G().pool, [&](VkCommandBuffer cmd) {           //~
    target.Begin(cmd);                                                                  //~
    objects->Bind(cmd, *pair);                     // vertex and fragment bound; the other three stages: nothing
    DrawState state;                               // Lesson 100's six, at their defaults
    state.cullMode = VK_CULL_MODE_NONE;
    state.depthTest = state.depthWrite = false;    // state: nothing culled, no depth test
    objects->RecordState(cmd, {64u, 32u}, state);  // every state a draw needs, set
    target.PushA(cmd);                                                                  //~
    vkCmdDraw(cmd, 3u, 1u, 0u, 0u);                // triangle A: 90 pixels; the layer said nothing
    target.End(cmd);                                                                    //~
    });                                                                                 //~
    CHECK(bool(ran));
    const uint32_t lit = target.Lit();                                                  //~
    CHECK(lit == 90u);
    CHECK(Said().empty());
    WRONG("swapped", lit == 76u);
    WRONG("nothing_written", lit == 0u);
    WRONG("no_vertex_input", Saw("VUID-vkCmdDraw-None-04914") && Said().size() == 1u && lit == 90u);
    WRONG("six_left_out", Saw("VUID-vkCmdDraw-None-07840") && Saw("VUID-vkCmdDraw-None-07842"));
    WRONG("no_blend_equation", lit == 90u && Said().empty());
    WRONG("no_stencil_op", lit == 90u && Said().empty());
    WRONG("no_primitive_restart", Saw("VUID-vkCmdDraw-None-04879"));
    objects->Destroy(device.Handle(), *pair);                                           //~
}
