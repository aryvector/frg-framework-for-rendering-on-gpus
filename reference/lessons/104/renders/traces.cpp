// Lesson 104's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 104 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/Rasterizer/ConservativeRasterization.cpp), which is linked first, so
// the answer's definitions are what runs.
// Step 6 runs on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357, through the
// engine's own Instance and Device. The messenger is the engine's, given a callback that keeps every message. Steps 7
// and 8 are arithmetic and need no GPU. The triangles are Lesson 103's, as frg/tests/Test104ConservativeRasterization.cpp
// gives them.
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <Rasterizer/ConservativeRasterization.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::Rasterizer;

namespace
{
[[noreturn]] void Stop(const char* what, const std::string& detail)
{
    std::printf("%s: %s\n", what, detail.c_str());
    std::exit(2);
}

std::vector<std::string>& Said()   // every message the layer gave, in order
{
    static std::vector<std::string> said;
    return said;
}

// The course's GPU through the engine: one instance with validation and a device made without the extension (the
// course's GPU does not offer it). Never destroyed: the process ends after the traces.
struct Gpu
{
    Instance instance;
    Device device;
};
Gpu& G()
{
    static Gpu* g = [] {
        auto instance = InstanceBuilder()
                            .SetApplicationName("lesson 104 traces")
                            .SetValidation(true)
                            .SetDebugCallback([](MessageSeverity, const char* m) { Said().push_back(m ? m : ""); })
                            .Build();
        if (!instance) Stop("no instance", instance.GetError().Detail());
        auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
        if (!device) Stop("no device", device.GetError().Detail());
        return new Gpu{std::move(instance).Value(), std::move(device).Value()};
    }();
    return *g;
}

bool Says(const std::vector<std::string>& problems, const char* text)
{
    for (const std::string& p : problems)
        if (p.find(text) != std::string::npos) return true;
    return false;
}

// The tests' device that offers everything, with room for 0.75 of a pixel more.
ConservativeSupport Capable()
{
    ConservativeSupport s;
    s.extension = s.primitiveUnderestimation = s.conservativePointAndLineRasterization = true;
    s.maxExtraPrimitiveOverestimationSize = 0.75f;
    s.extraPrimitiveOverestimationSizeGranularity = 0.25f;
    return s;
}

const std::array<float, 6> kTriangle{4.0f, 12.0f, 14.0f, 12.5f, 6.5f, 27.0f};
const std::array<float, 6> kSpike{17.0f, 14.0f, 30.3f, 28.4f, 18.2f, 15.6f};
const std::array<float, 6> kNearMiss{19.0f, 7.0f, 13.9f, 7.9f, 25.9f, 27.7f};
constexpr VkConservativeRasterizationModeEXT kOver = VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT;
constexpr VkConservativeRasterizationModeEXT kUnder = VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT;
} // namespace

// ---- Step 6

TRACE(step6)
{
    Device& device = G().device;                                                           //~
    ConservativeSupport s = QueryConservative(device.PhysicalHandle());
    // s.extension: false; the three sizes 0, the four answers false
    CHECK(!s.extension);
    CHECK(s.primitiveOverestimationSize == 0.0f && s.maxExtraPrimitiveOverestimationSize == 0.0f &&
          s.extraPrimitiveOverestimationSizeGranularity == 0.0f);
    CHECK(!s.primitiveUnderestimation && !s.conservativePointAndLineRasterization && !s.degenerateTrianglesRasterized &&
          !s.fullyCoveredFragmentShaderInputVariable);
    CHECK(Said().empty());
    WRONG("always_found", s.extension);
    WRONG("size_without", !s.extension && s.maxExtraPrimitiveOverestimationSize == 0.5f);
    WRONG("never_found", !s.extension && s.maxExtraPrimitiveOverestimationSize == 0.0f);
    WRONG("props_always", !s.extension && s.maxExtraPrimitiveOverestimationSize == 0.0f && Said().empty());
    WRONG("degenerate_not_copied", !s.extension && !s.degenerateTrianglesRasterized);
}

// ---- Step 7

TRACE(step7)
{
    ConservativeSupport none;                       // a device that offers nothing: every field 0 or false
    std::vector<std::string> p = ValidateConservative(none, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT, 0.0f,
                                                      VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
    // p: 3 problems, one naming VK_EXT_conservative_rasterization, one primitiveUnderestimation, one 08892
    CHECK(p.size() == 3u);
    CHECK(Says({p[0]}, "VK_EXT_conservative_rasterization") && Says({p[1]}, "primitiveUnderestimation") &&
          Says({p[2]}, "08892"));
    WRONG("returns_early", p.size() == 1u);
    ConservativeSupport some = none;
    some.extension = true;
    some.maxExtraPrimitiveOverestimationSize = 0.75f;
    p = ValidateConservative(some, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.8f,
                             VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    // p: "an extra size of 0.800000, outside 0 to 0.750000 (VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769)"
    CHECK(p == std::vector<std::string>{std::string("an extra size of 0.800000, outside 0 to 0.750000 (VUID-") +
                                        "VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769)"});
    VkPipelineRasterizationConservativeStateCreateInfoEXT state =
        ConservativeState(VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.5f);
    // state: sType ..._CONSERVATIVE_STATE_CREATE_INFO_EXT, pNext null, flags 0, OVERESTIMATE, 0.5
    CHECK(state.sType == VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT);
    CHECK(state.pNext == nullptr && state.flags == 0u);
    CHECK(state.conservativeRasterizationMode == VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT);
    CHECK(state.extraPrimitiveOverestimationSize == 0.5f);
}

TRACE(byhand_step7)
{
    const ConservativeSupport none;
    const ConservativeSupport c = Capable();
    // the table's rows, with the tests' capable device (max 0.75) unless the row says otherwise
    CHECK(ValidateConservative(none, VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT, 9.0f, VK_PRIMITIVE_TOPOLOGY_POINT_LIST).empty());
    WRONG("disabled_checked", ValidateConservative(none, VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT, 9.0f,
                                                   VK_PRIMITIVE_TOPOLOGY_POINT_LIST).size() == 3u);
    CHECK(ValidateConservative(c, kOver, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).empty());
    CHECK(ValidateConservative(c, kOver, 0.75f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP).empty());
    const std::vector<std::string> below = ValidateConservative(c, kOver, -0.25f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    CHECK(below.size() == 1u && Says(below, "01769"));
    WRONG("upper_only", below.empty());
    const std::vector<std::string> nan = ValidateConservative(c, kOver, std::nanf(""), VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    CHECK(nan.size() == 1u && Says(nan, "01769"));
    WRONG("nan_through", nan.empty());
    const std::vector<std::string> five = ValidateConservative(c, kUnder, 5.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    CHECK(five.size() == 1u && Says(five, "01769"));
    WRONG("size_only_over", five.empty());
    CHECK(ValidateConservative(c, kUnder, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).empty());
    ConservativeSupport over = c;
    over.primitiveUnderestimation = false;
    const std::vector<std::string> u = ValidateConservative(over, kUnder, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    CHECK(u.size() == 1u && Says(u, "underestimation"));
    ConservativeSupport triangles = c;
    triangles.conservativePointAndLineRasterization = false;
    for (const VkPrimitiveTopology t : {VK_PRIMITIVE_TOPOLOGY_POINT_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_STRIP,
                                        VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY, VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY})
    {
        const std::vector<std::string> l = ValidateConservative(triangles, kOver, 0.0f, t);
        CHECK(l.size() == 1u && Says(l, "conservativePointAndLineRasterization") && Says(l, "08892"));
    }
    CHECK(ValidateConservative(triangles, kOver, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN).empty());
    CHECK(ValidateConservative(triangles, kOver, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST_WITH_ADJACENCY).empty());
    WRONG("adjacency_not_checked", ValidateConservative(triangles, kOver, 0.0f, VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY).empty());
    // a mode left at 0 is DISABLED
    CHECK(VkConservativeRasterizationModeEXT(0) == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT);
    CHECK(ConservativeState(kUnder, 0.0f).conservativeRasterizationMode == kUnder);
    WRONG("mode_dropped", ConservativeState(kUnder, 0.0f).conservativeRasterizationMode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT);
}

// ---- Step 8

TRACE(step8)
{
    const std::array<float, 6> needle{2.0f, 3.0f, 29.0f, 5.0f, 29.0f, 5.6f};   // Lesson 103's needle
    bool touch = OverestimateCovers(needle, 1u, 2u);   // touch: true, its corner (2, 3) is the pixel's corner
    CHECK(touch);
    WRONG("touching_separates", !touch);
    bool grown = OverestimateCovers(needle, 1u, 2u, 0.25f);   // grown: true
    CHECK(grown);
    bool whole = UnderestimateCovers(needle, 2u, 3u);   // whole: false, the needle is at most 0.6 of a pixel high
    CHECK(!whole);
    uint32_t n = CountCovered(needle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT);   // n: 43
    CHECK(n == 43u);
    WRONG("touching_separates", n == 38u);
    n = CountCovered(needle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.25f);   // n: 56
    CHECK(n == 56u);
    WRONG("grow_ignored", n == 43u);
}

TRACE(byhand_step8)
{
    const std::array<float, 6> needle{2.0f, 3.0f, 29.0f, 5.0f, 29.0f, 5.6f};
    const std::array<float, 6> reversed{kTriangle[0], kTriangle[1], kTriangle[4], kTriangle[5], kTriangle[2], kTriangle[3]};
    const std::array<float, 6> square{0.0f, 0.0f, 4.0f, 0.0f, 0.0f, 4.0f};
    // the table's rows
    CHECK(CountCovered(kTriangle, 32u, 32u, kOver) == 103u && CountCovered(kSpike, 32u, 32u, kOver) == 32u);
    CHECK(CountCovered(needle, 32u, 32u, kOver, 0.5f) == 71u);
    CHECK(CountCovered(kTriangle, 32u, 32u, kOver, 0.25f) == 115u && CountCovered(kTriangle, 32u, 32u, kOver, 0.5f) == 130u);
    CHECK(CountCovered(kSpike, 32u, 32u, kOver, 0.25f) == 48u && CountCovered(kSpike, 32u, 32u, kOver, 0.5f) == 58u);
    CHECK(OverestimateCovers(kSpike, 16u, 13u) && !OverestimateCovers(kSpike, 0u, 0u));
    CHECK(CountCovered(needle, 32u, 32u, kUnder) == 0u && CountCovered(kTriangle, 32u, 32u, kUnder) == 52u &&
          CountCovered(kSpike, 32u, 32u, kUnder) == 0u);
    CHECK(CountCovered(reversed, 32u, 32u, kUnder) == 52u);
    CHECK(UnderestimateCovers(square, 0u, 0u) && UnderestimateCovers(square, 1u, 1u) && !UnderestimateCovers(square, 2u, 2u));
    CHECK(!OverestimateCovers(kNearMiss, 20u, 9u));
    CHECK(CountCovered(kNearMiss, 32u, 32u, kOver) == 88u && CountCovered(kNearMiss, 32u, 32u, kUnder) == 26u);
    CHECK(CountCovered(kTriangle, 15u, 15u, kOver) == 34u && CountCovered(kTriangle, 15u, 15u, kUnder) == 15u);
    CHECK(CountCovered(kTriangle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) == 0u);
    bool wholeImpliesTouched = true;   // every pixel underestimation covers, overestimation covers too
    for (uint32_t y = 0; y < 32u; ++y)
        for (uint32_t x = 0; x < 32u; ++x)
            if (UnderestimateCovers(kTriangle, x, y) && !OverestimateCovers(kTriangle, x, y)) wholeImpliesTouched = false;
    CHECK(wholeImpliesTouched);
    // By hand: the wrong versions
    WRONG("touching_separates", CountCovered(kTriangle, 32u, 32u, kOver) == 96u && CountCovered(kSpike, 32u, 32u, kOver) == 29u);
    WRONG("one_winding", CountCovered(kTriangle, 32u, 32u, kUnder) == 52u && CountCovered(reversed, 32u, 32u, kUnder) == 0u &&
                             CountCovered(kNearMiss, 32u, 32u, kUnder) == 0u);
    WRONG("edges_excluded", !UnderestimateCovers(square, 0u, 0u) && !UnderestimateCovers(square, 1u, 1u) &&
                                CountCovered(kTriangle, 32u, 32u, kUnder) == 50u);
    WRONG("centre_only", CountCovered(needle, 32u, 32u, kUnder) == 7u && CountCovered(kTriangle, 32u, 32u, kUnder) == 76u);
    WRONG("no_normals", CountCovered(needle, 32u, 32u, kOver) == 116u && CountCovered(kSpike, 32u, 32u, kOver) == 240u);
    WRONG("no_square_axes", CountCovered(kSpike, 32u, 32u, kOver) == 45u && CountCovered(needle, 32u, 32u, kOver) == 43u);
    WRONG("grid_too_large", CountCovered(kTriangle, 15u, 15u, kOver) == 43u && CountCovered(kTriangle, 15u, 15u, kUnder) == 22u);
    WRONG("disabled_counted", CountCovered(kTriangle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) == 52u);
}
