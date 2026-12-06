#include "Pch.hpp"   // the standard library, for this module (frg/src/Shaders/Pch.hpp)
#include <Shaders/PipelineVariants.hpp>



namespace FRG::Shaders
{
// Lesson 21's Specialization::Info, as you wrote it there.
VkSpecializationInfo Specialization::Info() const noexcept
{
    VkSpecializationInfo info{};
    info.mapEntryCount = static_cast<uint32_t>(entries.size());
    info.pMapEntries = entries.data();
    info.dataSize = data.size() * sizeof(VkBool32);             // in bytes: each value is four
    info.pData = data.data();
    return info;
}

//@@ step 6
namespace
{
bool FeatureOn(uint32_t key, uint32_t i) noexcept { return ((key >> i) & 1u) != 0u; }

// The bits of key at or past the number of features: they name no feature.
uint32_t StrayBits(size_t featureCount, uint32_t key) noexcept
{
    return featureCount >= 32u ? 0u : key & ~((1u << featureCount) - 1u);
}
} // namespace

bool IsValidKey(const std::vector<Feature>& features, uint32_t key) noexcept
{
    if (StrayBits(features.size(), key) != 0u) return false;
    for (uint32_t i = 0; i < features.size(); ++i)
    {
        if (!FeatureOn(key, i)) continue;
        if ((key & features[i].needs) != features[i].needs) return false;   // something it needs is off
        if ((key & features[i].excludes) != 0u) return false;               // something it excludes is on
    }
    return true;
}

std::vector<std::string> ExplainInvalid(const std::vector<Feature>& features, uint32_t key)
{
    std::vector<std::string> why;
    const uint32_t n = static_cast<uint32_t>(features.size());
    for (uint32_t i = 0; i < n; ++i)
    {
        if (!FeatureOn(key, i)) continue;
        for (uint32_t j = 0; j < n; ++j)
        {
            const uint32_t bit = 1u << j;
            if ((features[i].needs & bit) != 0u && !FeatureOn(key, j))
                why.push_back(features[i].name + " needs " + features[j].name + ", which is off");
            // A pair that excludes each other both ways is said once, under the earlier feature.
            const bool both = (features[j].excludes & (1u << i)) != 0u;
            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && (i < j || !both))
                why.push_back(features[i].name + " and " + features[j].name + " cannot both be on");
        }
    }
    for (uint32_t b = n; b < 32u; ++b)
        if (FeatureOn(key, b)) why.push_back("bit " + std::to_string(b) + " names no feature; there are " + std::to_string(n));
    return why;
}
//@@ end

//@@ step 7
uint32_t Canonical(const std::vector<Feature>& features, uint32_t key) noexcept
{
    for (bool changed = true; changed;)   // until a pass clears nothing
    {
        changed = false;
        for (uint32_t i = 0; i < features.size(); ++i)
        {
            const uint32_t with = features[i].onlyWith;
            if (FeatureOn(key, i) && with != 0u && (key & with) != with)
            {
                key &= ~(1u << i);
                changed = true;
            }
        }
    }
    return key;
}

uint64_t CountValid(const std::vector<Feature>& features)
{
    uint64_t valid = 0u;
    for (uint64_t key = 0u; key < (uint64_t{1} << features.size()); ++key)
        if (IsValidKey(features, static_cast<uint32_t>(key))) ++valid;
    return valid;
}

std::vector<uint32_t> VariantsToBuild(const std::vector<Feature>& features, const std::vector<uint32_t>& used)
{
    std::vector<uint32_t> build;
    for (const uint32_t key : used)
        if (IsValidKey(features, key)) build.push_back(Canonical(features, key));
    std::sort(build.begin(), build.end());
    build.erase(std::unique(build.begin(), build.end()), build.end());
    return build;
}

uint64_t CountDistinct(const std::vector<Feature>& features)
{
    std::vector<uint32_t> every;
    for (uint64_t key = 0u; key < (uint64_t{1} << features.size()); ++key)
        every.push_back(static_cast<uint32_t>(key));
    return VariantsToBuild(features, every).size();
}
//@@ end

//@@ step 8
Specialization SpecializationFor(const std::vector<Feature>& features, uint32_t key)
{
    Specialization s;
    for (uint32_t i = 0; i < features.size(); ++i)
    {
        // constant_id i, at byte 4 * i, four bytes: a SPIR-V boolean's data is a VkBool32.
        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});
        s.data.push_back(FeatureOn(key, i) ? VK_TRUE : VK_FALSE);
    }
    return s;
}
//@@ end
} // namespace FRG::Shaders
