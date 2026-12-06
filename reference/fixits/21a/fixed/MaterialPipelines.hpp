// MaterialPipelines.hpp - a colleague's table of pipelines, one per distinct description.
// "Two materials that need the same pipeline share it: we build each pipeline once, keyed on the state that matters."
#pragma once
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <cstdint>
#include <string>
#include <unordered_map>

// The key of a description: GraphicsPipelineBuilder::Hash, which mixes every field of it.
inline uint64_t KeyOf(const FRG::Pipelines::GraphicsPipelineBuilder& builder)
{
    return builder.Hash();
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
