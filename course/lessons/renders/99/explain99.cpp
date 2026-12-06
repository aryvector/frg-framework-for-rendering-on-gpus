// Lesson 99, Step 6: what ExplainInvalid says for the figure's keys, and what a feature table outside the
// precondition does (a mask naming a bit no feature owns). Built and run by hand, from the course's folder, with your
// PipelineVariants.cpp once Step 6 passes (explain99.out is from the course's reference code, which is "My code"):
//   g++ -std=c++20 -I frg/include -I frg/src/Shaders lessons/renders/99/explain99.cpp frg/src/Shaders/PipelineVariants.cpp -o explain99
//   ./explain99 > explain99.out          (g++ 13.3.0, 22 November 2026)
#include <Shaders/PipelineVariants.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace FRG::Shaders;

static void Show(const char* what, const std::vector<Feature>& f, uint32_t key)
{
    const auto why = ExplainInvalid(f, key);
    std::printf("%s: IsValidKey %s, ExplainInvalid gives %zu\n", what, IsValidKey(f, key) ? "true" : "false", why.size());
    for (const auto& s : why) std::printf("    \"%s\"\n", s.c_str());
}

int main()
{
    const std::vector<Feature> eight{{"normal map", 1u << 1, 0u, 0u}, {"tangents", 0u, 0u, 0u},
                                     {"alpha test", 0u, 1u << 3, 0u}, {"alpha blend", 0u, 1u << 2, 0u},
                                     {"shadows", 0u, 0u, 0u},         {"soft shadows", 0u, 0u, 1u << 4},
                                     {"fog", 0u, 0u, 0u},             {"height fog", 0u, 0u, 1u << 6}};
    Show("the lesson's eight features, key 0x0d", eight, 0x0du);
    const std::vector<Feature> oneWay{{"a", 0u, 0u, 0u}, {"b", 0u, 1u << 0, 0u}};
    Show("b excludes a, a excludes nothing, key 0x3", oneWay, 0x3u);
    const std::vector<Feature> outside{{"a", 1u << 5, 0u, 0u}, {"b", 0u, 0u, 0u}};
    Show("outside the precondition: a needs bit 5 of two features, key 0x1", outside, 0x1u);
    return 0;
}
