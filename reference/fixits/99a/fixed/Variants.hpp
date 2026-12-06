// A colleague's variant list: "the engine's VariantsToBuild, with each key made canonical first, so the check sees the
// key that is built". A material that asks for a contradiction gets a pipeline.
#pragma once

#include <Shaders/PipelineVariants.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace colleague
{

inline std::vector<uint32_t> Variants(const std::vector<FRG::Shaders::Feature>& features, const std::vector<uint32_t>& used)
{
    std::vector<uint32_t> build;
    for (const uint32_t key : used)
        if (FRG::Shaders::IsValidKey(features, key)) build.push_back(FRG::Shaders::Canonical(features, key));   // the key asked for, checked
    std::sort(build.begin(), build.end());
    build.erase(std::unique(build.begin(), build.end()), build.end());
    return build;
}

} // namespace colleague
