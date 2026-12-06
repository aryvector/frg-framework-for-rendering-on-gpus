#include "Pch.hpp"   // the standard library, for this module (frg/src/RayTracing/Pch.hpp)
#include <RayTracing/RtPipelineBuilder.hpp>

#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Shaders/ShaderModule.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

namespace FRG::RayTracing
{

//@@ step 8
bool IsRayTracingStage(ShaderStage stage) noexcept
{
    return stage == ShaderStage::RayGeneration || stage == ShaderStage::Miss || stage == ShaderStage::ClosestHit ||
           stage == ShaderStage::AnyHit || stage == ShaderStage::Intersection || stage == ShaderStage::Callable;
}

uint32_t RtPipelineBuilder::AddStage(ShaderStageDesc stage)
{
    if (!IsRayTracingStage(stage.stage))
    {
        AssertionFailed("IsRayTracingStage(stage)", std::string("a ") + std::string(NameOf(stage.stage)) + " shader is not a ray tracing stage");
        return VK_SHADER_UNUSED_KHR;                                // nothing added, and the index says so
    }
    desc_.stages.push_back(std::move(stage));
    return uint32_t(desc_.stages.size() - 1u);
}

uint32_t RtPipelineBuilder::AddShader(const std::filesystem::path& file)
{
    const std::optional<ShaderStage> stage = StageFromExtension(file);
    if (!stage)
    {
        AssertionFailed("StageFromExtension(file)", file.generic_string() + ": the extension names no shader stage: give the stage");
        return VK_SHADER_UNUSED_KHR;
    }
    return AddShader(file, *stage);
}

uint32_t RtPipelineBuilder::AddShader(const std::filesystem::path& file, ShaderStage stage, std::vector<ShaderDefine> defines)
{
    ShaderStageDesc s;
    s.stage = stage;
    s.file = file;
    s.defines = std::move(defines);
    return AddStage(std::move(s));
}

uint32_t RtPipelineBuilder::AddShader(const ShaderCode& code)
{
    ShaderStageDesc s;
    s.stage = code.stage;
    s.spirv = code.spirv;
    return AddStage(std::move(s));
}

uint32_t RtPipelineBuilder::AddShader(VkShaderModule module, ShaderStage stage, std::string entryPoint)
{
    ShaderStageDesc s;
    s.stage = stage;
    s.module = module;
    s.entryPoint = std::move(entryPoint);                          // copied: the builder owns the name
    return AddStage(std::move(s));
}
//@@ end

//@@ step 9
namespace
{
// A group of the type given with every stage field VK_SHADER_UNUSED_KHR: the caller sets the ones it uses.
VkRayTracingShaderGroupCreateInfoKHR UnusedGroup(VkRayTracingShaderGroupTypeKHR type)
{
    VkRayTracingShaderGroupCreateInfoKHR g{};
    g.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
    g.type = type;
    g.generalShader = VK_SHADER_UNUSED_KHR;
    g.closestHitShader = VK_SHADER_UNUSED_KHR;
    g.anyHitShader = VK_SHADER_UNUSED_KHR;
    g.intersectionShader = VK_SHADER_UNUSED_KHR;
    return g;
}
} // namespace

uint32_t RtPipelineBuilder::AddGeneralGroup(uint32_t stage)
{
    VkRayTracingShaderGroupCreateInfoKHR g = UnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR);
    g.generalShader = stage;
    desc_.groups.push_back(g);
    return uint32_t(desc_.groups.size() - 1u);
}

uint32_t RtPipelineBuilder::AddTriangleHitGroup(uint32_t closestHit, uint32_t anyHit)
{
    VkRayTracingShaderGroupCreateInfoKHR g = UnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR);
    g.closestHitShader = closestHit;
    g.anyHitShader = anyHit;
    desc_.groups.push_back(g);
    return uint32_t(desc_.groups.size() - 1u);
}

uint32_t RtPipelineBuilder::AddProceduralHitGroup(uint32_t intersection, uint32_t closestHit, uint32_t anyHit)
{
    VkRayTracingShaderGroupCreateInfoKHR g = UnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR);
    g.intersectionShader = intersection;
    g.closestHitShader = closestHit;
    g.anyHitShader = anyHit;
    desc_.groups.push_back(g);
    return uint32_t(desc_.groups.size() - 1u);
}
//@@ end

//@@ step 10
RtPipelineBuilder& RtPipelineBuilder::SetMaxRecursionDepth(uint32_t depth)
{
    desc_.maxRecursionDepth = depth;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout layout)
{
    desc_.setLayouts.push_back(layout);
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset, uint32_t size)
{
    VkPushConstantRange r{};
    r.stageFlags = stages;
    r.offset = offset;
    r.size = size;
    desc_.pushConstants.push_back(r);
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::SetLayout(VkPipelineLayout layout)
{
    desc_.layout = layout;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddDynamicState(VkDynamicState state)
{
    if (std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), state) == desc_.dynamicStates.end())
        desc_.dynamicStates.push_back(state);                       // once: Vulkan forbids a state listed twice
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddFlags(VkPipelineCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::SetCache(VkPipelineCache cache)
{
    desc_.cache = cache;
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

RtPipelineBuilder& RtPipelineBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end

//@@ step 11
void AssembleRayTracingPipeline(const RayTracingPipelineDesc& desc, std::span<const VkShaderModule> modules, VkPipelineLayout layout,
                                RtPipelineAssembly& out)
{
    out.stages.clear();
    for (size_t i = 0; i < desc.stages.size(); ++i)
    {
        VkPipelineShaderStageCreateInfo s{};
        s.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        s.stage = ToVulkan(desc.stages[i].stage);
        s.module = i < modules.size() && modules[i] != VK_NULL_HANDLE ? modules[i] : desc.stages[i].module;
        s.pName = desc.stages[i].entryPoint.c_str();               // points into desc: it must outlive out
        out.stages.push_back(s);
    }
    out.groups = desc.groups;
    out.dynamic = {};
    out.dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    out.dynamic.dynamicStateCount = uint32_t(desc.dynamicStates.size());
    out.dynamic.pDynamicStates = desc.dynamicStates.data();
    out.info = {};
    out.info.sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR;
    out.info.pNext = LinkExtensionStructs(desc.extensionStructs);
    out.info.flags = desc.flags;
    out.info.stageCount = uint32_t(out.stages.size());
    out.info.pStages = out.stages.data();
    out.info.groupCount = uint32_t(out.groups.size());
    out.info.pGroups = out.groups.data();
    out.info.maxPipelineRayRecursionDepth = desc.maxRecursionDepth;
    out.info.pDynamicState = desc.dynamicStates.empty() ? nullptr : &out.dynamic;
    out.info.layout = layout;
    out.info.basePipelineIndex = -1;
}
//@@ end

//@@ step 12
namespace
{
// "a miss stage", "an any-hit stage": the stage's name, lower case, with its article.
std::string KindOf(ShaderStage stage)
{
    std::string name(NameOf(stage));
    name[0] = char(std::tolower(static_cast<unsigned char>(name[0])));
    const bool vowel = std::string("aeiou").find(name[0]) != std::string::npos;
    return (vowel ? "an " : "a ") + name + " stage";
}
} // namespace

std::vector<std::string> RtPipelineBuilder::Validate(uint32_t deviceMaxRecursion) const
{
    std::vector<std::string> problems;
    const uint32_t count = uint32_t(desc_.stages.size());
    bool rayGeneration = false;
    for (size_t n = 0; n < desc_.groups.size(); ++n)
    {
        const VkRayTracingShaderGroupCreateInfoKHR& g = desc_.groups[n];
        const std::string at = "group " + std::to_string(n) + ": ";
        // A stage index that names nothing; true when it names a stage that can be looked at.
        auto exists = [&](uint32_t index) {
            if (index < count) return true;
            problems.push_back(at + "stage " + std::to_string(index) + " does not exist; there are " + std::to_string(count));
            return false;
        };
        // A hit group's stage of the wrong kind, said with the slot it is in.
        auto wantKind = [&](uint32_t index, ShaderStage kind, const char* slot) {
            if (index == VK_SHADER_UNUSED_KHR || !exists(index)) return;
            if (desc_.stages[index].stage != kind)
                problems.push_back(at + "its " + slot + ", stage " + std::to_string(index) + ", is " + KindOf(desc_.stages[index].stage));
        };
        if (g.type == VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR)
        {
            if (!exists(g.generalShader)) continue;
            const ShaderStage kind = desc_.stages[g.generalShader].stage;
            if (kind == ShaderStage::RayGeneration) rayGeneration = true;
            else if (kind != ShaderStage::Miss && kind != ShaderStage::Callable)
                problems.push_back(at + "a general group's stage must be ray generation, miss or callable; stage " +
                                   std::to_string(g.generalShader) + " is " + KindOf(kind));
            continue;
        }
        wantKind(g.closestHitShader, ShaderStage::ClosestHit, "closest hit");
        wantKind(g.anyHitShader, ShaderStage::AnyHit, "any hit");
        if (g.type == VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR)
        {
            if (g.intersectionShader == VK_SHADER_UNUSED_KHR) problems.push_back(at + "a procedural hit group needs an intersection stage");
            else wantKind(g.intersectionShader, ShaderStage::Intersection, "intersection");
        }
    }
    if (!rayGeneration) problems.push_back("no ray generation group: nothing can start a ray");
    if (desc_.maxRecursionDepth > deviceMaxRecursion)
        problems.push_back("recursion depth " + std::to_string(desc_.maxRecursionDepth) + " exceeds the device's " + std::to_string(deviceMaxRecursion));
    return problems;
}
//@@ end

//@@ step 13
Result<Pipeline> RtPipelineBuilder::Build(const Device& device) const
{
    auto fail = [](Error e) {
        e.Context("Could not build the ray tracing pipeline");
        LogError() << LogCategory() << e << End();
        return e;
    };
    // First the function: without the extension there is no pipeline to build, and no limit worth checking against.
    auto create = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(vkGetDeviceProcAddr(device.Handle(), "vkCreateRayTracingPipelinesKHR"));
    if (!create) return fail(Error(ErrorCode::ExtensionMissing, "vkCreateRayTracingPipelinesKHR is not available: enable VK_KHR_ray_tracing_pipeline"));
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{};
    rt.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR;
    VkPhysicalDeviceProperties2 p2{};
    p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    p2.pNext = &rt;
    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &p2);
    if (const std::vector<std::string> problems = Validate(rt.maxRayRecursionDepth); !problems.empty())
    {
        std::string all;
        for (const std::string& p : problems) all += "\n  " + p;
        return fail(Error(ErrorCode::InvalidArgument, "the ray tracing pipeline description is not valid:" + all));
    }

    // Each stage's module: yours, or made here from its code or file and destroyed when Build returns.
    std::vector<ShaderModule> owned;
    std::vector<VkShaderModule> modules;
    for (const ShaderStageDesc& s : desc_.stages)
    {
        if (s.module) { modules.push_back(s.module); continue; }
        Result<ShaderModule> m = [&]() -> Result<ShaderModule> {
            if (!s.spirv.empty()) return ShaderModule::Create(device, s.spirv, s.stage);
            Result<ShaderCode> code = LoadShaderCode(s.file, s.stage, s.defines);   // a .spv, or GLSL compiled
            if (!code) return code.GetError();
            return ShaderModule::Create(device, *code);
        }();
        if (!m)
        {
            // Logged already, where it happened (LoadShaderCode, CompileGlsl or Create): the context only, not a second record.
            Error e = m.GetError();
            e.Context("Could not build the ray tracing pipeline");
            return e;
        }
        modules.push_back(m->Handle());
        owned.push_back(std::move(m).Value());
    }

    Pipeline out;
    out.bindPoint_ = VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR;
    VkPipelineLayout layout = desc_.layout;
    if (layout) out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{VK_NULL_HANDLE});
    else
    {
        VkPipelineLayoutCreateInfo li{};
        li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        li.setLayoutCount = uint32_t(desc_.setLayouts.size());
        li.pSetLayouts = desc_.setLayouts.data();
        li.pushConstantRangeCount = uint32_t(desc_.pushConstants.size());
        li.pPushConstantRanges = desc_.pushConstants.data();
        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0)
            return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));
        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});
    }

    // The create-info as AssembleRayTracingPipeline makes it, the modules made here in place of the files and code.
    RtPipelineAssembly a;
    AssembleRayTracingPipeline(desc_, modules, layout, a);
    VkPipeline pipe = VK_NULL_HANDLE;
    if (const VkResult r = create(device.Handle(), VK_NULL_HANDLE, desc_.cache, 1u, &a.info, nullptr, &pipe); r < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateRayTracingPipelinesKHR", r));
    out.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(pipe, Pipeline::PipelineDeleter{device.Handle()});
    device.SetObjectName(VK_OBJECT_TYPE_PIPELINE, uint64_t(pipe), desc_.debugName);
    LogInfo() << LogCategory() << "Ray tracing pipeline built: " << uint64_t(a.stages.size()) << " stages, " << uint64_t(desc_.groups.size())
              << " groups" << End();
    return out;
}
//@@ end

} // namespace FRG::RayTracing
