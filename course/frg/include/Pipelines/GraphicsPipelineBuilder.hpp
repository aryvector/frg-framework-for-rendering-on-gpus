/**
 * @file    GraphicsPipelineBuilder.hpp
 * @brief   Fluent assembly of a graphics pipeline, and, at the end of this file, of a compute pipeline
 *          (ComputePipelineDesc, ComputePipelineBuilder: Lessons 21 and 55).
 * @details Design discussion: lessons/21-pipeline-builder.html
 *
 *          The one thing to know before reading further: Vulkan's create-info
 *          structures are shallow. They hold pointers into arrays you own. So
 *          this builder keeps state in owned containers and only materialises
 *          the pointer-bearing structures inside @ref Build. Caching them
 *          earlier dangles the moment a container grows.
 */
#pragma once

#include <Core/Log.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Core/Result.hpp>
#include <Shaders/ShaderModule.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
struct DeviceFeatures;
} // namespace FRG::Devices

namespace FRG::Shaders
{
struct Specialization;
struct ReflectionResult;
} // namespace FRG::Shaders

namespace FRG::Descriptors
{
class DescriptorSetLayout;
} // namespace FRG::Descriptors

namespace FRG::Pipelines
{


enum class CullMode  { None, Front, Back, FrontAndBack };
enum class FrontFace { CounterClockwise, Clockwise };
enum class PolygonMode { Fill, Line, Point };
enum class BlendMode { Opaque, AlphaBlend, Additive, PremultipliedAlpha };

/// @brief   The colour-blend state a BlendMode stands for — Opaque: blending off; AlphaBlend: source
///          alpha over one-minus-source-alpha; Additive: one plus one; PremultipliedAlpha: one over
///          one-minus-source-alpha. Every mode writes all four channels.
[[nodiscard]] VkPipelineColorBlendAttachmentState BlendStateFor(BlendMode mode) noexcept;

/// Where one stage's code comes from: exactly one of a file, SPIR-V words, or a module of yours.
struct ShaderStageDesc final
{
    Shaders::ShaderStage      stage{Shaders::ShaderStage::Vertex};
    std::filesystem::path     file;                  ///< loaded — or compiled, if GLSL — when the pipeline is built
    std::vector<Shaders::ShaderDefine> defines;               ///< for a GLSL file
    std::vector<uint32_t>     spirv;                 ///< or the code itself
    VkShaderModule            module{VK_NULL_HANDLE};///< or a module of yours, used as it is and never destroyed
    std::string               entryPoint{"main"};
    const Shaders::Specialization*     specialization{nullptr};   ///< yours, alive until the pipeline is built (Lessons 99, 153)
    VkPipelineShaderStageCreateFlags flags{0u};          ///< REQUIRE_FULL_SUBGROUPS, say (Lesson 153)
};

/// One colour attachment: its format, and how what the shader writes is blended into it.
struct ColorAttachmentDesc final
{
    VkFormat                            format{VK_FORMAT_UNDEFINED};
    /// the attachment blend state a BlendMode stands for: Opaque turns blending off; AlphaBlend is source x alpha + destination x (1 - alpha)
    VkPipelineColorBlendAttachmentState blend{BlendStateFor(BlendMode::Opaque)};
};

/**
 * @brief   Everything a graphics pipeline is made of. The rasterisation, multisample and depth-stencil
 *          states are Vulkan's own structures: the builder's setters write their fields, and the
 *          Set...State overrides replace them whole — pNext included, so an extension structure of
 *          yours (conservative rasterisation, say) chains straight onto the state it extends. The one
 *          exception is the multisample state's pSampleMask: the mask is sampleMask, set by SetSampleMask.
 */
struct GraphicsPipelineDesc final
{
    GraphicsPipelineDesc();

    std::vector<ShaderStageDesc>                   stages;
    std::vector<VkVertexInputBindingDescription>   vertexBindings;
    std::vector<VkVertexInputAttributeDescription> vertexAttributes;
    VkPrimitiveTopology                            topology{VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    bool                                           primitiveRestart{false};
    uint32_t                                       patchControlPoints{0u};   ///< tessellation; 0: none
    uint32_t                                       viewportCount{1u};
    VkPipelineRasterizationStateCreateInfo         rasterization{};           ///< fill, back faces culled, counter-clockwise, width 1
    VkPipelineMultisampleStateCreateInfo           multisample{};             ///< one sample
    uint32_t                                       sampleMask{0xFFFFFFFFu};
    VkPipelineDepthStencilStateCreateInfo          depthStencil{};            ///< depth test off, write on, LESS; stencil masks 0xFF
    std::vector<ColorAttachmentDesc>               colorAttachments;
    bool                                           logicOpEnable{false};
    VkLogicOp                                      logicOp{VK_LOGIC_OP_COPY};
    float                                          blendConstants[4]{0.0f, 0.0f, 0.0f, 0.0f};
    VkFormat                                       depthFormat{VK_FORMAT_UNDEFINED};
    VkFormat                                       stencilFormat{VK_FORMAT_UNDEFINED};
    uint32_t                                       viewMask{0u};              ///< multiview
    VkRenderPass                                   renderPass{VK_NULL_HANDLE}; ///< set: for a render pass, not dynamic rendering (Lesson 67)
    uint32_t                                       subpass{0u};               ///< with renderPass: which of its subpasses
    std::vector<VkDescriptorSetLayout>             setLayouts;
    std::vector<VkPushConstantRange>               pushConstants;
    VkPipelineLayout                               layout{VK_NULL_HANDLE};    ///< yours; otherwise Build makes one
    std::vector<VkDynamicState>                    dynamicStates{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineCreateFlags                          flags{0u};
    VkPipeline                                     basePipeline{VK_NULL_HANDLE};
    VkPipelineCache                                cache{VK_NULL_HANDLE};
    std::string                                    debugName;
    std::vector<void*>                             extensionStructs;          ///< extend VkGraphicsPipelineCreateInfo
};

/**
 * @brief   The pointer-linked structures one vkCreateGraphicsPipelines call reads. Neither copyable nor
 *          movable: every structure here points at others here, and a copy's pointers would still aim
 *          into the original, which the compiler now refuses to let happen.
 */
class GraphicsPipelineAssembly final
{
public:
    GraphicsPipelineAssembly() = default;
    GraphicsPipelineAssembly(const GraphicsPipelineAssembly&) = delete;
    GraphicsPipelineAssembly& operator=(const GraphicsPipelineAssembly&) = delete;
    GraphicsPipelineAssembly(GraphicsPipelineAssembly&&) = delete;
    GraphicsPipelineAssembly& operator=(GraphicsPipelineAssembly&&) = delete;

    VkGraphicsPipelineCreateInfo                     info{};
    std::vector<VkPipelineShaderStageCreateInfo>     stages;
    std::vector<VkSpecializationInfo>                specializations;   ///< one a stage; a stage with one points here
    VkPipelineVertexInputStateCreateInfo             vertexInput{};
    VkPipelineInputAssemblyStateCreateInfo           inputAssembly{};
    VkPipelineTessellationStateCreateInfo            tessellation{};
    VkPipelineViewportStateCreateInfo                viewport{};
    VkPipelineRasterizationStateCreateInfo           rasterization{};
    VkPipelineMultisampleStateCreateInfo             multisample{};
    VkPipelineDepthStencilStateCreateInfo            depthStencil{};
    std::vector<VkPipelineColorBlendAttachmentState> blendAttachments;
    VkPipelineColorBlendStateCreateInfo              colorBlend{};
    VkPipelineDynamicStateCreateInfo                 dynamic{};
    std::vector<VkFormat>                            colorFormats;
    VkPipelineRenderingCreateInfo                    rendering{};
};

/**
 * @brief   Fills @p out with the create-info @p desc describes: one stage per desc.stages entry using the
 *          matching handle in @p modules; @p layout; tessellation state only when patchControlPoints is
 *          not 0; viewport and scissor counts from viewportCount (their values are dynamic); a dynamic
 *          state only when there are dynamic states; dynamic rendering's formats and view mask in a
 *          VkPipelineRenderingCreateInfo chained first, your structures after it; a base pipeline with
 *          the DERIVATIVE flag.
 * @warning @p out points into @p desc — entry point names, vertex arrays — so @p desc must outlive it.
 */
void AssembleGraphicsPipeline(const GraphicsPipelineDesc& desc, std::span<const VkShaderModule> modules,
                              VkPipelineLayout layout, GraphicsPipelineAssembly& out);

/// @brief   What the log says a pipeline is: "2 stages, 1 colour attachment, depth test LESS".
[[nodiscard]] std::string DescribePipeline(const GraphicsPipelineDesc& desc);

/**
 * @brief   The device features @p desc draws with that @p enabled does not have, one message each naming the setting
 *          and the DeviceBuilder setter that turns the feature on (Lesson 23): polygon mode LINE or POINT needs
 *          fillModeNonSolid (VUID-VkPipelineRasterizationStateCreateInfo-polygonMode-01507); a line width other than 1,
 *          unless the width is dynamic state, needs wideLines (VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00749);
 *          depth clamp needs depthClamp (Lesson 24; VUID-VkPipelineRasterizationStateCreateInfo-depthClampEnable-00782);
 *          depth bias with a clamp other than 0, unless the bias is dynamic state, needs depthBiasClamp (Lesson 25;
 *          VUID-VkGraphicsPipelineCreateInfo-pDynamicStates-00754); sample shading needs sampleRateShading (Lesson 45;
 *          VUID-VkPipelineMultisampleStateCreateInfo-sampleShadingEnable-00784), and alpha to one needs alphaToOne
 *          (VUID-VkPipelineMultisampleStateCreateInfo-alphaToOneEnable-00785).
 *          An app made with App::CreateDevice has no DeviceBuilder: it asks for the same features in its
 *          DeviceFeatureSet, each a member of VkPhysicalDeviceFeatures (`.Require(&VkPhysicalDeviceFeatures::fillModeNonSolid)`,
 *          and so on), and passes Device().EnabledFeatures() as @p enabled, which then has them.
 * @return  Empty when the device can draw @p desc.
 */
[[nodiscard]] std::vector<std::string> MissingDeviceFeatures(const GraphicsPipelineDesc& desc, const Devices::DeviceFeatures& enabled);

/**
 * @brief   Declares a graphics pipeline setting by setting, then builds it.
 * @details Every field of GraphicsPipelineDesc has a setter, named for what it does. Flags are raw and
 *          ORed; structures of yours chain with AddExtensionStruct; your own layout, cache, modules or
 *          base pipeline are used as given; and the Set...State overrides take Vulkan's own structures
 *          for anything else.
 *
 *          SetEntryPoint changes the shader added LAST, as the command line's Set functions change the
 *          option added last.
 *
 * @code
 * auto pipeline = GraphicsPipelineBuilder()
 *     .AddShader("shaders/lit.vert")
 *     .AddShader("shaders/lit.frag")
 *     .AddVertexBinding(0u, sizeof(Vertex))
 *     .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position))
 *     .AddColorAttachment(swapchainFormat)
 *     .SetDepthFormat(VK_FORMAT_D32_SFLOAT)
 *     .SetDepthTest(true, VK_COMPARE_OP_LESS)
 *     .SetCullMode(CullMode::Back)
 *     .Build(device);
 * @endcode
 */
class GraphicsPipelineBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "GraphicsPipeline".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"GraphicsPipeline"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    GraphicsPipelineBuilder() = default;

    //------------------------------------------------------------------ shaders
    /// A file: .spv loaded, GLSL compiled when the pipeline is built. The stage from the extension —
    /// one that names none (common.glsl) is a bug: give the stage.
    GraphicsPipelineBuilder& AddShader(const std::filesystem::path& file);
    GraphicsPipelineBuilder& AddShader(const std::filesystem::path& file, Shaders::ShaderStage stage,
                                       std::vector<Shaders::ShaderDefine> defines = {});
    GraphicsPipelineBuilder& AddShader(const Shaders::ShaderCode& code);
    GraphicsPipelineBuilder& AddShader(std::span<const uint32_t> spirv, Shaders::ShaderStage stage);
    GraphicsPipelineBuilder& AddShader(const Shaders::ShaderModule& module);            ///< yours, by its stage
    GraphicsPipelineBuilder& AddShader(VkShaderModule module, Shaders::ShaderStage stage);
    GraphicsPipelineBuilder& SetEntryPoint(std::string name);                  ///< of the shader added last
    /// The constants for the last stage of @p stage added — Lesson 99's variants. Keep @p specialization alive until Build returns.
    GraphicsPipelineBuilder& SetSpecialization(Shaders::ShaderStage stage, const Shaders::Specialization& specialization);
    GraphicsPipelineBuilder& SetPatchControlPoints(uint32_t points);          ///< tessellation

    //------------------------------------------------------------- vertex input
    /// @param stride Bytes between consecutive vertices. Usually sizeof(Vertex).
    GraphicsPipelineBuilder& AddVertexBinding(uint32_t binding, uint32_t stride,
                                              VkVertexInputRate rate = VK_VERTEX_INPUT_RATE_VERTEX);
    /// @param location Matches @c layout(location = N) in the vertex shader.
    GraphicsPipelineBuilder& AddVertexAttribute(uint32_t location, uint32_t binding, VkFormat format, uint32_t offset);
    /// One binding of @p stride, and an attribute per reflected input: float inputs, packed tightly in location order —
    /// a vec2 at 0, the next input after it. Other layouts (normalised bytes, gaps): AddVertexAttribute, one by one.
    GraphicsPipelineBuilder& AddVertexLayoutFromReflection(const Shaders::ReflectionResult& reflection,
                                                           uint32_t binding, uint32_t stride);

    //----------------------------------------------------------------- assembly
    GraphicsPipelineBuilder& SetTopology(VkPrimitiveTopology topology);   ///< how vertices form primitives; triangle list by default
    GraphicsPipelineBuilder& SetPrimitiveRestart(bool enabled);   ///< lets a special index (all ones) restart a strip or fan; off by default

    //------------------------------------------------------------ rasterisation
    GraphicsPipelineBuilder& SetPolygonMode(PolygonMode mode);   ///< fill, lines or points; lines and points need the fillModeNonSolid feature
    GraphicsPipelineBuilder& SetCullMode(CullMode mode);
    GraphicsPipelineBuilder& SetFrontFace(FrontFace face);   ///< which winding counts as the front, for culling (Lesson 21's test measures it)
    GraphicsPipelineBuilder& SetLineWidth(float width);   ///< width of lines in pixels; anything but 1 needs the wideLines feature
    GraphicsPipelineBuilder& SetDepthBias(bool enabled);   ///< offsets depth as it is written - shadow maps use it against self-shadowing acne
    GraphicsPipelineBuilder& SetDepthBias(float constantFactor, float slopeFactor, float clamp = 0.0f);  ///< and turns it on; a clamp other than 0 needs the depthBiasClamp feature (Lesson 25)
    GraphicsPipelineBuilder& SetDepthClamp(bool enabled);   ///< clamps depth to the range instead of clipping at near and far; needs the depthClamp feature
    GraphicsPipelineBuilder& SetRasterizerDiscard(bool enabled);   ///< stops after the vertex stages: nothing is rasterized
    GraphicsPipelineBuilder& SetViewportCount(uint32_t count);
    /// Replaces the whole rasterisation state — its pNext too, for an extension structure of yours.
    GraphicsPipelineBuilder& SetRasterizationState(const VkPipelineRasterizationStateCreateInfo& state);

    //-------------------------------------------------------------- multisample
    GraphicsPipelineBuilder& SetSampleCount(VkSampleCountFlagBits samples);   ///< samples per pixel; must match the attachments' images
    /// Shades per sample rather than per pixel: costly; fixes aliasing inside shaders. Needs the sampleRateShading feature (Lesson 45).
    GraphicsPipelineBuilder& SetSampleShading(bool enabled, float minSampleShading = 1.0f);
    GraphicsPipelineBuilder& SetSampleMask(uint32_t mask);   ///< which samples may be written; all by default
    GraphicsPipelineBuilder& SetAlphaToCoverage(bool enabled);   ///< alpha decides how many samples a fragment covers - soft edges for foliage under MSAA
    GraphicsPipelineBuilder& SetAlphaToOne(bool enabled);   ///< alpha replaced by 1 after coverage; needs the alphaToOne feature (Lesson 45)
    /// The whole multisample state at once, in place of the setters above, pNext included. Its pSampleMask is not
    /// used: the create-info always points at the description's mask, so give the mask with SetSampleMask.
    GraphicsPipelineBuilder& SetMultisampleState(const VkPipelineMultisampleStateCreateInfo& state);

    //---------------------------------------------------------- depth, stencil
    GraphicsPipelineBuilder& SetDepthTest(bool enabled, VkCompareOp compare = VK_COMPARE_OP_LESS);
    GraphicsPipelineBuilder& SetDepthWrite(bool enabled);   ///< writes depth when the test passes; off for transparent surfaces drawn after opaque ones
    GraphicsPipelineBuilder& SetDepthFormat(VkFormat format);
    GraphicsPipelineBuilder& SetDepthBoundsTest(bool enabled, float min = 0.0f, float max = 1.0f);   ///< discards fragments whose stored depth lies outside [min, max]; needs the depthBounds feature
    GraphicsPipelineBuilder& SetStencilTest(bool enabled);
    GraphicsPipelineBuilder& SetStencilOps(const VkStencilOpState& front, const VkStencilOpState& back);
    /// Compare mask, write mask and reference, for both faces, as static state.
    GraphicsPipelineBuilder& SetStencilMasks(uint32_t compareMask, uint32_t writeMask, uint32_t reference);
    GraphicsPipelineBuilder& SetStencilFormat(VkFormat format);   ///< the stencil attachment's format, for dynamic rendering; none by default
    GraphicsPipelineBuilder& SetDepthStencilState(const VkPipelineDepthStencilStateCreateInfo& state);   ///< the whole depth and stencil state at once, in place of the setters above

    //-------------------------------------------------------------------- colour
    GraphicsPipelineBuilder& AddColorAttachment(VkFormat format, BlendMode blend = BlendMode::Opaque);
    GraphicsPipelineBuilder& AddColorAttachment(VkFormat format, const VkPipelineColorBlendAttachmentState& blend);
    /// One colour attachment of @p format, replacing any added — the common single-target case.
    GraphicsPipelineBuilder& SetColorFormat(VkFormat format);
    GraphicsPipelineBuilder& SetColorWriteMask(uint32_t attachment, VkColorComponentFlags mask);   ///< which channels of one colour attachment are written
    /// one attachment's blend factors and operations, beyond what a BlendMode offers
    GraphicsPipelineBuilder& SetBlendEquation(uint32_t attachment,
                                              VkBlendFactor srcColor, VkBlendFactor dstColor, VkBlendOp colorOp,
                                              VkBlendFactor srcAlpha, VkBlendFactor dstAlpha, VkBlendOp alphaOp);
    GraphicsPipelineBuilder& SetLogicOp(bool enabled, VkLogicOp op = VK_LOGIC_OP_COPY);   ///< bitwise operations instead of blending, for integer formats; off by default
    GraphicsPipelineBuilder& SetBlendConstants(float r, float g, float b, float a);   ///< the colour CONSTANT_COLOR blend factors read; 0, 0, 0, 0 by default
    GraphicsPipelineBuilder& SetViewMask(uint32_t mask);                       ///< multiview
    /**
     * @brief   A pipeline for subpass @p subpass of @p pass, instead of for dynamic rendering (Lesson 67).
     * @details The render pass then says the attachments' formats: the colour attachments added here still give one
     *          blend state each (their formats are not used), and the depth and stencil formats and the view mask
     *          are not used. AssembleGraphicsPipeline puts the pass and subpass in the create info and chains no
     *          VkPipelineRenderingCreateInfo.
     */
    GraphicsPipelineBuilder& SetRenderPass(VkRenderPass pass, uint32_t subpass = 0u);

    //-------------------------------------------------------------------- layout
    GraphicsPipelineBuilder& AddDescriptorSetLayout(const Descriptors::DescriptorSetLayout& layout);
    GraphicsPipelineBuilder& AddDescriptorSetLayout(VkDescriptorSetLayout layout);
    GraphicsPipelineBuilder& AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset, uint32_t size);
    /// Push-constant ranges from reflection, merged across stages. Set layouts need a device, which a builder does not have: make
    /// them with DescriptorSetLayoutBuilder::AddFromReflection, then AddDescriptorSetLayout.
    GraphicsPipelineBuilder& AddLayoutFromReflection(const Shaders::ReflectionResult& reflection);
    /// A pipeline layout of yours: Build makes none, and set layouts or push constants added are a mistake.
    GraphicsPipelineBuilder& SetLayout(VkPipelineLayout layout);

    //-------------------------------------------------------------------- the rest
    GraphicsPipelineBuilder& AddDynamicState(VkDynamicState state);            ///< viewport and scissor are there already
    GraphicsPipelineBuilder& AddFlags(VkPipelineCreateFlags flags);            ///< ORed into what is there
    GraphicsPipelineBuilder& SetBasePipeline(VkPipeline base);                 ///< a derivative of it
    GraphicsPipelineBuilder& SetCache(const PipelineCache& cache);
    GraphicsPipelineBuilder& SetCache(VkPipelineCache cache);
    GraphicsPipelineBuilder& SetDebugName(std::string name);
    GraphicsPipelineBuilder& AddExtensionStruct(void* structure);             ///< AppendExtensionStruct (Lesson 06)
    /// Discards all state, so one builder can produce several pipelines.
    GraphicsPipelineBuilder& Reset();

    [[nodiscard]] const GraphicsPipelineDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] GraphicsPipelineDesc Desc() && { return std::move(desc_); }

    /**
     * @brief   Checks the state makes sense, without creating anything: one message per problem, empty
     *          when ready. Needs no device, so it is tested directly — and a message naming the missing
     *          piece beats a validation-layer error, and beats a driver crash by a wide margin.
     * @par What to check
     * A vertex stage (or a mesh stage), and a fragment stage whenever there is a colour attachment: a depth-only
     * pass (a shadow map: no colour attachment, a depth format) may have none, and then writes only depth. Each
     * stage with exactly one source (AddStage already refuses a stage added twice). Tessellation shaders and patch control points together, or neither. Primitive restart
     * only with a strip or a fan (Lesson 22: Vulkan needs a feature for it with lists and patch lists). At least
     * one colour attachment or a depth or stencil format: a pipeline that writes nothing is a mistake. A depth
     * format whenever depth testing is on; a stencil format whenever
     * stencil testing is. Every vertex attribute's binding added; no two attributes at one location. A
     * push-constant range within the 128 bytes every device guarantees. SetLayout together with set
     * layouts or push constants, which would be ignored. The DERIVATIVE flag with no base pipeline.
     */
    [[nodiscard]] std::vector<std::string> Validate() const;

    /**
     * @brief   One number for the whole description, the same for two builders that describe the same pipeline
     *          and almost always different when a setting differs: a key for finding a pipeline already built.
     *          64 bits cannot tell every description apart; a table that must never be wrong compares on a match.
     * @warning Never hash the raw bytes of the state structures: their padding is uninitialised. Structures on a
     *          pNext chain (AddExtensionStruct, or chained onto a state) are not seen.
     * @par What must hold
     * Each field goes into the value explicitly, a stage's flags and specialization constants included, and the order
     * of the setter calls does not leak into it: the stages are taken in order of stage, and the vertex bindings,
     * attributes and push-constant ranges sorted, before they are combined.
     */
    [[nodiscard]] uint64_t Hash() const noexcept;

    /**
     * @brief   Loads or compiles each stage's code, makes the layout unless SetLayout gave one, assembles
     *          the create-info and creates the pipeline.
     * @par What must hold
     * A description Validate finds anything wrong with is InvalidArgument, one error listing it all, and nothing is
     * created. Then a pipeline that needs what the device's enabled features lack (MissingDeviceFeatures, Lesson 23) is
     * FeatureUnsupported, every message in one error. Each stage's module: a module of yours as it is; SPIR-V words
     * made into one by ShaderModule::Create; a file through LoadShaderCode — which logs the compile — and then Create.
     * The modules made here are destroyed when Build returns; the ones you were given are kept. The create-info is a
     * GraphicsPipelineAssembly filled by AssembleGraphicsPipeline, a local of Build: it must outlive the
     * vkCreateGraphicsPipelines call that reads it. A negative result from vkCreatePipelineLayout or
     * vkCreateGraphicsPipelines is VulkanCallFailed, naming the call: checked by hand, not with FRG_CHECK, so that
     * Build can log it.
     * @par What to log
     * Success, at Info: "Pipeline built: " + DescribePipeline(desc) + " (7.6 ms)". Every failure is logged once:
     * one from a stage's code (a compile error, a .spv that is not SPIR-V) where it happened, and returned with
     * "Could not build the pipeline" added; Build's own (a broken description, a Vulkan call refused) at Error,
     * by Build, with the same context.
     */
    [[nodiscard]] Core::Result<Pipeline> Build(const Devices::Device& device) const;

private:
    ShaderStageDesc* LastStage(std::string_view what);
    GraphicsPipelineBuilder& AddStage(ShaderStageDesc stage);
    GraphicsPipelineDesc desc_;
};

/// Everything a compute pipeline is made of.
struct ComputePipelineDesc final
{
    ShaderStageDesc                    shader = [] { ShaderStageDesc s; s.stage = Shaders::ShaderStage::Compute; return s; }();
    std::vector<VkDescriptorSetLayout> setLayouts;
    std::vector<VkPushConstantRange>   pushConstants;
    VkPipelineLayout                   layout{VK_NULL_HANDLE};
    VkPipelineCreateFlags              flags{0u};
    VkPipelineCache                    cache{VK_NULL_HANDLE};
    std::string                        debugName;
    std::vector<void*>                 extensionStructs;          ///< extend VkComputePipelineCreateInfo
};

/// @brief   The VkComputePipelineCreateInfo @p desc describes, with @p module and @p layout; your
///          structures chained into pNext. Points into @p desc: keep it alive.
[[nodiscard]] VkComputePipelineCreateInfo MakeComputePipelineCreateInfo(const ComputePipelineDesc& desc,
                                                                        VkShaderModule module, VkPipelineLayout layout);

/// @brief   The compute equivalent. Far smaller, because compute has less state.
class ComputePipelineBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "ComputePipeline".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"ComputePipeline"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    ComputePipelineBuilder() = default;
    ComputePipelineBuilder& SetShader(const std::filesystem::path& file, std::vector<Shaders::ShaderDefine> defines = {});
    /// Each SetShader replaces the shader, and with it the entry point, the specialization and the stage flags: call it
    /// first, then those. Code from LoadShaderCode or CompileGlsl: its SPIR-V is kept, as words are.
    ComputePipelineBuilder& SetShader(const Shaders::ShaderCode& code);
    ComputePipelineBuilder& SetShader(std::span<const uint32_t> spirv);
    ComputePipelineBuilder& SetShader(const Shaders::ShaderModule& module);
    ComputePipelineBuilder& SetShader(VkShaderModule module);
    ComputePipelineBuilder& SetEntryPoint(std::string name);
    /// The shader's specialization constants — a workgroup size from the device, say (local_size_x_id, compiled for Vulkan
    /// 1.3 as CompileGlsl does, is LocalSizeId: the device needs maintenance4). Keep @p specialization alive until Build returns.
    ComputePipelineBuilder& SetSpecialization(const Shaders::Specialization& specialization);
    ComputePipelineBuilder& AddStageFlags(VkPipelineShaderStageCreateFlags flags);   ///< REQUIRE_FULL_SUBGROUPS, say
    ComputePipelineBuilder& AddDescriptorSetLayout(const Descriptors::DescriptorSetLayout& layout);
    ComputePipelineBuilder& AddDescriptorSetLayout(VkDescriptorSetLayout layout);
    ComputePipelineBuilder& AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset, uint32_t size);
    /// Push-constant ranges from reflection. Set layouts: DescriptorSetLayoutBuilder::AddFromReflection, then AddDescriptorSetLayout.
    ComputePipelineBuilder& AddLayoutFromReflection(const Shaders::ReflectionResult& reflection);
    ComputePipelineBuilder& SetLayout(VkPipelineLayout layout);
    ComputePipelineBuilder& AddFlags(VkPipelineCreateFlags flags);
    ComputePipelineBuilder& SetCache(const PipelineCache& cache);
    ComputePipelineBuilder& SetCache(VkPipelineCache cache);
    ComputePipelineBuilder& SetDebugName(std::string name);
    ComputePipelineBuilder& AddExtensionStruct(void* structure);
    ComputePipelineBuilder& Reset();

    [[nodiscard]] const ComputePipelineDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] ComputePipelineDesc Desc() && { return std::move(desc_); }
    /// The module (made here from the file or the SPIR-V, unless one was given, and destroyed here); the layout, yours
    /// or made from the set layouts and push-constant ranges; MakeComputePipelineCreateInfo with the specialization;
    /// vkCreateComputePipelines, through the cache if one was set. No shader is InvalidArgument. Logs "Compute pipeline
    /// built: shaders/blur.comp (1.2 ms)" at Info (the file, or "SPIR-V, 812 words", or "a shader module"); a failure once.
    [[nodiscard]] Core::Result<Pipeline> Build(const Devices::Device& device) const;

private:
    ComputePipelineDesc desc_;
};

} // namespace FRG::Pipelines