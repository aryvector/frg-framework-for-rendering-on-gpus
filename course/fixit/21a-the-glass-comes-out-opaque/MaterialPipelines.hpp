// MaterialPipelines.hpp - a colleague's table of pipelines, one per distinct description.
// "Two materials that need the same pipeline share it: we build each pipeline once, keyed on the state that matters."
#pragma once
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

// The key of a description: the shaders, culling and the depth test, which is what tells our materials apart.
inline uint64_t KeyOf(const FRG::Pipelines::GraphicsPipelineBuilder& builder)
{
    const FRG::Pipelines::GraphicsPipelineDesc& d = builder.Desc();
    uint64_t key = 0xCBF29CE484222325ull;
    const auto mix = [&](uint64_t v) { key ^= v + 0x9E3779B97F4A7C15ull + (key << 6) + (key >> 2); };
    for (const FRG::Pipelines::ShaderStageDesc& s : d.stages)
        mix(std::hash<std::string>{}(s.file.generic_string()));
    mix(d.rasterization.cullMode);
    mix(d.depthStencil.depthTestEnable);
    mix(d.depthStencil.depthCompareOp);
    return key;
}

// The pipeline for a material: the one already built for an equal key, or a new one, named after the material.
class MaterialPipelines
{
public:
    const std::string& PipelineFor(const std::string& material, const FRG::Pipelines::GraphicsPipelineBuilder& builder)
    {
        const uint64_t key = KeyOf(builder);
        const auto found = built_.find(key);
        if (found != built_.end())
            return found->second;                               // shared: no second pipeline built
        return built_.emplace(key, material).first->second;     // a new pipeline, called after this material
    }
    size_t Built() const { return built_.size(); }

private:
    std::unordered_map<uint64_t, std::string> built_;
};
