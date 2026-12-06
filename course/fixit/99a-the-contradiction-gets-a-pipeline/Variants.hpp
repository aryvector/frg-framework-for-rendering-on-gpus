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
    {
        const uint32_t canonical = FRG::Shaders::Canonical(features, key);   // the key that is built
        if (FRG::Shaders::IsValidKey(features, canonical)) build.push_back(canonical);
    }
    std::sort(build.begin(), build.end());
    build.erase(std::unique(build.begin(), build.end()), build.end());
    return build;
}

} // namespace colleague
