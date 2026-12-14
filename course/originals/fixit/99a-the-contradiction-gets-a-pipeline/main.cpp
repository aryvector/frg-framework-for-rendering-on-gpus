// fixit 99a - "The contradiction gets a pipeline." Run it, read what it reports, and fix Variants.hpp; leave main.cpp
// as it is. main.cpp describes three features and one material that asks for a contradiction, and asks the colleague's
// Variants and your Lesson 99 VariantsToBuild what to build. It passes when they agree.
#include "Variants.hpp"

#include <Shaders/PipelineVariants.hpp>

#include <cstdio>
#include <string>
#include <vector>

int main()
{
    // bit 0 rain; bit 1 wet, which only matters with rain; bit 2 dry, which excludes wet
    const std::vector<FRG::Shaders::Feature> features = {{"rain", 0u, 0u, 0u}, {"wet", 0u, 0u, 1u << 0}, {"dry", 0u, 1u << 1, 0u}};
    const uint32_t material = (1u << 1) | (1u << 2);   // wet and dry
    auto names = [&](const std::vector<uint32_t>& keys) {
        std::string s;
        for (const uint32_t key : keys)
        {
            std::string one;
            for (uint32_t i = 0; i < features.size(); ++i)
                if ((key >> i) & 1u) one += (one.empty() ? "" : " and ") + features[i].name;
            s += (s.empty() ? "" : ", ") + (one.empty() ? std::string("none") : one);
        }
        return s.empty() ? std::string("nothing") : s;
    };
    const std::vector<uint32_t> theirs = colleague::Variants(features, {material});
    const std::vector<uint32_t> mine = FRG::Shaders::VariantsToBuild(features, {material});
    std::printf("the material asks for: %s\n", names({material}).c_str());
    for (const std::string& why : FRG::Shaders::ExplainInvalid(features, material)) std::printf("  invalid: %s\n", why.c_str());
    std::printf("the colleague builds:  %s\n", names(theirs).c_str());
    std::printf("VariantsToBuild:       %s\n", names(mine).c_str());
    if (theirs == mine) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: an invalid material was built as another\n");
    return 1;
}
