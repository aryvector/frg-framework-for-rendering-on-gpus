// Lesson 99's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 99 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Shaders/PipelineVariants.cpp), which is linked first, so the answer's
// definitions are what runs. No trace needs a GPU: what the GPU's shader saw is in make.out (measure99.cpp).
#include <Shaders/PipelineVariants.hpp>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

using namespace FRG::Shaders;

namespace
{
using Words = std::vector<std::string>;
using Keys = std::vector<uint32_t>;

// The tests' eight features (Test99PipelineVariants.cpp, LessonFeatures), the table of Step 4.
std::vector<Feature> Eight()
{
    return {{"normal map", 1u << 1, 0u, 0u}, {"tangents", 0u, 0u, 0u},        {"alpha test", 0u, 1u << 3, 0u},
            {"alpha blend", 0u, 1u << 2, 0u}, {"shadows", 0u, 0u, 0u},          {"soft shadows", 0u, 0u, 1u << 4},
            {"fog", 0u, 0u, 0u},              {"height fog", 0u, 0u, 1u << 6}};
}
bool Same(const Feature& a, const Feature& b)
{
    return a.name == b.name && a.needs == b.needs && a.excludes == b.excludes && a.onlyWith == b.onlyWith;
}
bool SameTable(const std::vector<Feature>& a, const std::vector<Feature>& b)
{
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (!Same(a[i], b[i])) return false;
    return true;
}
// Entry i: constantID i, offset 4 x i, size 4, for each of the eight.
bool EntriesByFeature(const Specialization& s)
{
    if (s.entries.size() != 8u) return false;
    for (uint32_t i = 0; i < 8u; ++i)
        if (s.entries[i].constantID != i || s.entries[i].offset != 4u * i || s.entries[i].size != 4u) return false;
    return true;
}
} // namespace

// Step 1: Lesson 21's Specialization::Info, shown again.
TRACE(step1)
{
    Specialization spec;
    spec.entries = {{0u, 0u, 4u}};          // constant 0: its value at byte 0, 4 bytes long
    CHECK(spec.entries.size() == 1u && spec.entries[0].constantID == 0u && spec.entries[0].offset == 0u &&
          spec.entries[0].size == 4u);
    spec.data = {200u};                     // that value: 200
    CHECK(spec.data.size() == 1u && spec.data[0] == 200u);
    VkSpecializationInfo info = spec.Info();
        // mapEntryCount 1, pMapEntries spec.entries.data()
        // dataSize 4: in bytes, not values; pData spec.data.data()
    CHECK(info.mapEntryCount == 1u && info.pMapEntries == spec.entries.data() && info.dataSize == 4u &&
          info.pData == static_cast<const void*>(spec.data.data()));
}

// Step 1: the key for tangents and fog (the figure), and Step 2's counting, arithmetic and the answer's counts.
TRACE(byhand_step1_2)
{
    CHECK(((1u << 1) | (1u << 6)) == 0b01000010u && 0b01000010u == 66u);
    CHECK((1u << 8) == 256u && 256u * 3u / 4u * 3u / 4u == 144u && 144u * 3u / 4u * 3u / 4u == 81u);
    const auto f = Eight();
    CHECK(CountValid(f) == 144u && CountDistinct(f) == 81u);
    // a quarter of the keys: normal map without tangents; of the rest, a quarter with both alpha modes
    uint32_t noTangents = 0u, bothAlpha = 0u;
    for (uint32_t k = 0u; k < 256u; ++k)
    {
        if ((k & 1u) && !(k & 2u)) ++noTangents;
        else if ((k & 4u) && (k & 8u)) ++bothAlpha;
    }
    CHECK(noTangents == 64u && bothAlpha == 48u && 256u - 64u - 48u == 144u);
    // soft shadows without shadows is the same pipeline as neither: four settings, three pipelines
    CHECK(Canonical(f, 1u << 5) == 0u && Canonical(f, 1u << 7) == 0u);
    // a bit no feature owns: bit 8 of eight features
    CHECK(!IsValidKey(f, 1u << 8));
}

// Step 4: the eight features as data.
TRACE(step4)
{
    std::vector<Feature> eight = {
        {"normal map", 1u << 1, 0u, 0u},     // needs bit 1: tangents
        {"tangents", 0u, 0u, 0u},
        {"alpha test", 0u, 1u << 3, 0u},     // excludes bit 3: alpha blend
        {"alpha blend", 0u, 1u << 2, 0u},    // excludes bit 2: alpha test
        {"shadows", 0u, 0u, 0u},
        {"soft shadows", 0u, 0u, 1u << 4},   // only with bit 4: shadows
        {"fog", 0u, 0u, 0u},
        {"height fog", 0u, 0u, 1u << 6},     // only with bit 6: fog
    };
    CHECK(SameTable(eight, Eight()));
    CHECK(Feature{}.needs == 0u && Feature{}.excludes == 0u && Feature{}.onlyWith == 0u);
}

TRACE(step6)
{
    const std::vector<Feature> eight = Eight();   //~
    bool a = IsValidKey(eight, 0b00000011);   // a: true: normal map, with the tangents it needs
    CHECK(a);
    bool b = IsValidKey(eight, 0b00000001);   // b: false: normal map without tangents
    CHECK(!b);
    bool c = IsValidKey(eight, 0b00001100);   // c: false: alpha test and alpha blend
    CHECK(!c);
    bool d = IsValidKey(eight, 1u << 8);      // d: false: bit 8 names no feature
    CHECK(!d);
    std::vector<std::string> why = ExplainInvalid(eight, 0b00001101);
    // why: "normal map needs tangents, which is off", "alpha test and alpha blend cannot both be on"
    CHECK(why == (Words{"normal map needs tangents, which is off", "alpha test and alpha blend cannot both be on"}));
    WRONG("mutual_twice", why == (Words{"normal map needs tangents, which is off",
                                        "alpha test and alpha blend cannot both be on",
                                        "alpha blend and alpha test cannot both be on"}));
    std::vector<std::string> none = ExplainInvalid(eight, 0b00000010);   // none: empty: tangents alone is valid
    CHECK(none.empty() && IsValidKey(eight, 0b00000010));
}

// Step 6: the further cases, By hand, and the reminder.
TRACE(byhand_step6)
{
    const auto eight = Eight();
    const std::vector<Feature> abc{{"a", 0u, 0u, 0u}, {"b", 0u, 0u, 0u}, {"c", 0b011u, 0u, 0u}};
    CHECK(!IsValidKey(abc, 0b101u) && ExplainInvalid(abc, 0b101u) == (Words{"c needs b, which is off"}));
    WRONG("needs_any", IsValidKey(abc, 0b101u));
    CHECK(IsValidKey(abc, 0b111u) && ExplainInvalid(abc, 0b111u).empty());
    CHECK(!IsValidKey(eight, 0b10u | (1u << 31)) &&
          ExplainInvalid(eight, 0b10u | (1u << 31)) == (Words{"bit 31 names no feature; there are 8"}));
    const std::vector<Feature> wide(32u, Feature{"x", 0u, 0u, 0u});
    CHECK(IsValidKey(wide, (1u << 31) | 1u) && ExplainInvalid(wide, (1u << 31) | 1u).empty());
    const std::vector<Feature> ab{{"a", 0u, 0u, 0u}, {"b", 0u, 0b01u, 0u}};
    CHECK(!IsValidKey(ab, 0b11u) && ExplainInvalid(ab, 0b11u) == (Words{"b and a cannot both be on"}));
    WRONG("one_way_never", !IsValidKey(ab, 0b11u) && ExplainInvalid(ab, 0b11u).empty());
    CHECK(!IsValidKey(ab, 0b1110u) && ExplainInvalid(ab, 0b1110u) == (Words{"bit 2 names no feature; there are 2",
                                                                              "bit 3 names no feature; there are 2"}));
    // By hand: alpha blend alone is valid; alpha test's rule binds only while alpha test is on
    CHECK(IsValidKey(eight, 0b00001000u) && ExplainInvalid(eight, 0b00001000u).empty());
    // the reminder: bits of a whole number, and numbers as text
    CHECK(0b1101u == 13u && (1u << 3) == 8u &&(0b1101u & 0b0110u) == 0b0100u && (~0b1u & 0b111u) == 0b110u);
    CHECK(std::to_string(9) == "9");
}

TRACE(step7)
{
    const std::vector<Feature> eight = Eight();   //~
    uint32_t s = Canonical(eight, 0b00100000);   // s: 0: soft shadows without shadows changes nothing
    CHECK(s == 0u);
    uint32_t t = Canonical(eight, 0b00110000);   // t: 0b00110000: with shadows, soft shadows stays
    CHECK(t == 0b00110000u);
    uint64_t valid = CountValid(eight);          // valid: 144
    CHECK(valid == 144u);
    WRONG("count_from_1", valid == 143u);
    uint64_t pipelines = CountDistinct(eight);   // pipelines: 81
    CHECK(pipelines == 81u);
    std::vector<uint32_t> build = VariantsToBuild(eight, {0b01000000, 0b01100000, 0b01000000});
    // build: {0b01000000}: fog; fog with soft shadows is fog, and each pipeline comes once
    CHECK(build == (Keys{0b01000000u}) && Canonical(eight, 0b01100000u) == 0b01000000u);
}

// Step 7: the further cases, By hand, and the reminder.
TRACE(byhand_step7)
{
    const auto eight = Eight();
    const std::vector<Feature> abc{{"a", 0u, 0u, 0u}, {"b", 0u, 0u, 0u}, {"c", 0u, 0u, 0b011u}};
    CHECK(Canonical(abc, 0b101u) == 0b001u && Canonical(abc, 0b111u) == 0b111u);
    const std::vector<Feature> cba{{"c", 0u, 0u, 0b010u}, {"b", 0u, 0u, 0b100u}, {"a", 0u, 0u, 0u}};
    CHECK(Canonical(cba, 0b011u) == 0u);
    WRONG("one_pass", Canonical(cba, 0b011u) == 0b001u);
    const std::vector<Feature> abc2{{"a", 0u, 0u, 0u}, {"b", 0u, 0u, 0b001u}, {"c", 0u, 0u, 0b010u}};
    CHECK(Canonical(abc2, 0b110u) == 0u);
    WRONG("one_pass_last_first", Canonical(abc2, 0b110u) == 0b100u && Canonical(cba, 0b011u) == 0u);
    CHECK(Canonical(eight, 0b10000010u) == 0b00000010u);
    CHECK(VariantsToBuild(eight, {0b01u, 0b10u, 0b11u}) == (Keys{0b10u, 0b11u}));
    CHECK(VariantsToBuild(eight, {0b00110000u, 0b10u, 0b11000000u, 0b10u}) == (Keys{0b10u, 0b00110000u, 0b11000000u}));
    const std::vector<Feature> weather{{"rain", 0u, 0u, 0u}, {"wet", 0u, 0u, 0b001u}, {"dry", 0u, 0b010u, 0u}};
    CHECK(VariantsToBuild(weather, {0b110u}).empty() && !IsValidKey(weather, 0b110u));
    // By hand: made canonical first, the material is dry alone, which breaks no rule
    CHECK(Canonical(weather, 0b110u) == 0b100u && IsValidKey(weather, 0b100u));
    WRONG("canonical_checked", VariantsToBuild(weather, {0b110u}) == (Keys{0b100u}));
    // the reminder: std::unique leaves what follows the end it returns; erase removes it (renders/unique99.out)
    std::vector<int> v{1, 1, 2, 3};
    const auto end = std::unique(v.begin(), v.end());
    CHECK(end - v.begin() == 3 && v[0] == 1 && v[1] == 2 && v[2] == 3 && v[3] == 3);
    v.erase(end, v.end());
    CHECK(v == (std::vector<int>{1, 2, 3}));
    std::vector<int> w{3, 1, 2};
    std::sort(w.begin(), w.end());
    CHECK(w == (std::vector<int>{1, 2, 3}));
}

TRACE(step8)
{
    const std::vector<Feature> eight = Eight();   //~
    Specialization s = SpecializationFor(eight, 0b01000010);
    // s.entries: 8; entry i: constantID i, offset 4 x i, size 4
    // s.data: 0, 1, 0, 0, 0, 0, 1, 0
    CHECK(s.entries.size() == 8u && s.data.size() == 8u);
    CHECK(EntriesByFeature(s));
    CHECK(s.data == (std::vector<VkBool32>{0u, 1u, 0u, 0u, 0u, 0u, 1u, 0u}));
    WRONG("ids_from_1", s.entries[1].constantID == 2u && s.entries[6].constantID == 7u);
    WRONG("bool_offsets", s.entries[6].offset == 6u && s.entries[6].size == 4u);
    WRONG("bit_in_place", s.data[1] == 2u && s.data[6] == 64u);
    WRONG("only_on", s.entries.size() == 2u && s.data.size() == 8u);
    VkSpecializationInfo info = s.Info();
    // info: mapEntryCount 8, dataSize 32, pMapEntries s.entries.data(), pData s.data.data()
    CHECK(info.mapEntryCount == 8u && info.dataSize == 32u && info.pMapEntries == s.entries.data() &&
          info.pData == static_cast<const void*>(s.data.data()));
}

// Step 8: By hand.
TRACE(byhand_step8)
{
    const Specialization s = SpecializationFor(Eight(), 0b01000010u);
    CHECK(s.entries[6].constantID == 6u && s.entries[6].offset == 24u && s.entries[6].size == 4u && s.data[6] == VK_TRUE);
    CHECK(VK_TRUE == 1u && VK_FALSE == 0u && sizeof(VkBool32) == 4u && (1u << 6) == 64u);
    const Specialization none = SpecializationFor(Eight(), 0u);
    CHECK(none.entries.size() == 8u && std::all_of(none.data.begin(), none.data.end(), [](VkBool32 v) { return v == VK_FALSE; }));
}
