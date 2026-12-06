/**
 * @file    Test104ConservativeRasterization.cpp
 * @brief   Lesson 104. What the device supports, the rules of conservative rasterization's state, the state itself,
 *          and the CPU model of both modes against Lesson 103's triangles.
 */
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <Rasterizer/ConservativeRasterization.hpp>

#include <array>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Rasterizer;

TEST_SUITE("L104")
{

namespace
{
bool Says(const std::vector<std::string>& problems, const char* text)
{
    for (const std::string& p : problems)
        if (p.find(text) != std::string::npos) return true;
    return false;
}

// Lesson 103's triangles: the needle, an ordinary triangle and the spike, in pixels of a 32 x 32 grid. Its
// triangles.bin winds the needle the other way (second and third corners swapped); no count here depends on winding.
const std::array<float, 6> kNeedle{2.0f, 3.0f, 29.0f, 5.0f, 29.0f, 5.6f};
const std::array<float, 6> kTriangle{4.0f, 12.0f, 14.0f, 12.5f, 6.5f, 27.0f};
const std::array<float, 6> kSpike{17.0f, 14.0f, 30.3f, 28.4f, 18.2f, 15.6f};
// Its long edge passes the pixel corners (20, 10) to (25, 25) at less than a millionth of a pixel (Lesson 104,
// renders/make.out section 5): float takes that for a touch; double, like the exact count, does not.
const std::array<float, 6> kNearMiss{19.0f, 7.0f, 13.9f, 7.9f, 25.9f, 27.7f};

ConservativeSupport Capable()   // a device that offers everything, with room for 0.75 pixels more
{
    ConservativeSupport s;
    s.extension = s.primitiveUnderestimation = s.conservativePointAndLineRasterization = true;
    s.primitiveOverestimationSize = 0.0f;
    s.maxExtraPrimitiveOverestimationSize = 0.75f;
    s.extraPrimitiveOverestimationSizeGranularity = 0.25f;
    return s;
}
} // namespace

FRG_TEST("The support is what Vulkan reports for it",
         "Lesson 104 measured the course's GPU without VK_EXT_conservative_rasterization: every property must then read 0 "
         "or false, never a limit the device does not have.",
         "The extension asked for by name; its property structure in the pNext of vkGetPhysicalDeviceProperties2, only "
         "with it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        const VkPhysicalDevice p = gpu.device.PhysicalHandle();
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(p, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME) == 0;
        const ConservativeSupport s = QueryConservative(p);
        CHECK(s.extension == has);
        if (has)
        {
            VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONSERVATIVE_RASTERIZATION_PROPERTIES_EXT};
            VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &c};
            vkGetPhysicalDeviceProperties2(p, &p2);
            CHECK(s.primitiveOverestimationSize == c.primitiveOverestimationSize);
            CHECK(s.maxExtraPrimitiveOverestimationSize == c.maxExtraPrimitiveOverestimationSize);
            CHECK(s.extraPrimitiveOverestimationSizeGranularity == c.extraPrimitiveOverestimationSizeGranularity);
            CHECK(s.primitiveUnderestimation == (c.primitiveUnderestimation == VK_TRUE));
            CHECK(s.conservativePointAndLineRasterization == (c.conservativePointAndLineRasterization == VK_TRUE));
            CHECK(s.degenerateTrianglesRasterized == (c.degenerateTrianglesRasterized == VK_TRUE));
            CHECK(s.fullyCoveredFragmentShaderInputVariable == (c.fullyCoveredFragmentShaderInputVariable == VK_TRUE));
        }
        else
        {
            CHECK(s.primitiveOverestimationSize == 0.0f);
            CHECK(s.maxExtraPrimitiveOverestimationSize == 0.0f);
            CHECK(s.extraPrimitiveOverestimationSizeGranularity == 0.0f);
            CHECK_FALSE((s.primitiveUnderestimation || s.conservativePointAndLineRasterization));
            CHECK_FALSE((s.degenerateTrianglesRasterized || s.fullyCoveredFragmentShaderInputVariable));
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Overestimation covers every pixel a triangle touches, edges and corners included",
         "Lesson 104 measured, by clipping in double, 43, 103 and 32 pixels touched by Lesson 103's needle, triangle and "
         "spike, 5, 7 and 3 more than the pixels left with an area; grown 0.25 a side, 56, 115 and 48; grown 0.5, 71, "
         "130 and 58. Exactly, in whole numbers, 88 for a triangle whose edge passes six pixel corners by less than a "
         "millionth of a pixel, which float counts as 94.",
         "Separating axes: the square's two and the three edges' normals; separated only with a gap, so touching covers; "
         "in double.")
{
    CHECK(CountCovered(kNeedle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT) == 43u);
    CHECK(CountCovered(kTriangle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT) == 103u);
    CHECK(CountCovered(kSpike, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT) == 32u);
    CHECK(CountCovered(kNeedle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.25f) == 56u);
    CHECK(CountCovered(kTriangle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.25f) == 115u);
    CHECK(CountCovered(kSpike, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.25f) == 48u);
    CHECK(CountCovered(kNeedle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.5f) == 71u);
    CHECK(CountCovered(kTriangle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.5f) == 130u);
    CHECK(CountCovered(kSpike, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.5f) == 58u);
    CHECK(OverestimateCovers(kNeedle, 1u, 2u));    // touched only at a corner (Lesson 104, Step 3)
    CHECK(OverestimateCovers(kSpike, 16u, 13u));   // touched only at the spike's corner, (17, 14)
    CHECK_FALSE(OverestimateCovers(kSpike, 0u, 0u));
    // a grid smaller than the triangle: its last row and column are counted, and none past them
    CHECK(CountCovered(kTriangle, 15u, 15u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT) == 34u);
    CHECK(CountCovered(kTriangle, 15u, 15u, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT) == 15u);
    // a near miss, which float counts as a touch: 94 and 27 in float, 88 and 26 exactly
    CHECK_FALSE(OverestimateCovers(kNearMiss, 20u, 9u));
    CHECK(CountCovered(kNearMiss, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT) == 88u);
    CHECK(CountCovered(kNearMiss, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT) == 26u);
}

FRG_TEST("Underestimation covers only pixels inside the triangle whole",
         "Lesson 104 measured 0, 52 and 0 pixels whole inside the needle, the triangle and the spike: a thin triangle "
         "covers no pixel whole, however many it touches.",
         "All four corners on the inside of every edge, or on an edge, with the corners going round either way.")
{
    CHECK(CountCovered(kNeedle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT) == 0u);
    CHECK(CountCovered(kTriangle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT) == 52u);
    const std::array<float, 6> reversed{kTriangle[0], kTriangle[1], kTriangle[4], kTriangle[5], kTriangle[2], kTriangle[3]};
    CHECK(CountCovered(reversed, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT) == 52u);   // either winding
    CHECK(CountCovered(kSpike, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT) == 0u);
    for (uint32_t y = 0; y < 32u; ++y)
        for (uint32_t x = 0; x < 32u; ++x)
            if (UnderestimateCovers(kTriangle, x, y)) CHECK(OverestimateCovers(kTriangle, x, y));   // whole implies touched
    const std::array<float, 6> square{0.0f, 0.0f, 4.0f, 0.0f, 0.0f, 4.0f};
    CHECK(UnderestimateCovers(square, 0u, 0u));    // corners on the edges count
    CHECK(UnderestimateCovers(square, 1u, 1u));    // its corner (2, 2) is on the long edge
    CHECK_FALSE(UnderestimateCovers(square, 2u, 2u));
    CHECK(CountCovered(kTriangle, 32u, 32u, VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) == 0u);
}

FRG_TEST("Each rule of conservative rasterization's state is reported",
         "Lesson 104's measure104.cpp (its own messenger: errors and warnings, returning VK_FALSE) measured layers 1.3.275 "
         "and 1.4.357 saying nothing of the state chained on a device without the extension, and the "
         "pipeline made: so the engine reports it, with the range of the extra size (01769) and what the device lacks.",
         "Nothing for DISABLED; the extension; the extra size in 0 to the maximum, in every mode (01769 has no condition); "
         "underestimation; "
         "points and lines.")
{
    const ConservativeSupport none;
    CHECK(ValidateConservative(none, VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT, 9.0f, VK_PRIMITIVE_TOPOLOGY_POINT_LIST).empty());
    CHECK(Says(ValidateConservative(none, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST),
               "VK_EXT_conservative_rasterization"));
    const ConservativeSupport c = Capable();
    CHECK(ValidateConservative(c, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).empty());
    CHECK(ValidateConservative(c, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.75f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP).empty());
    CHECK(Says(ValidateConservative(c, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.8f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST), "01769"));
    CHECK(Says(ValidateConservative(c, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, -0.25f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST), "01769"));
    CHECK(Says(ValidateConservative(c, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, std::nanf(""), VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST),
               "01769"));   // a NaN is no size in range
    // UNDERESTIMATE ignores the extra size, but the structure must still hold one in range: 01769 has no condition.
    CHECK(Says(ValidateConservative(c, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT, 5.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST),
               "01769"));
    CHECK(ValidateConservative(c, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST).empty());
    ConservativeSupport over = c;
    over.primitiveUnderestimation = false;
    CHECK(Says(ValidateConservative(over, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST),
               "underestimation"));
    ConservativeSupport triangles = c;
    triangles.conservativePointAndLineRasterization = false;
    CHECK(Says(ValidateConservative(triangles, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.0f, VK_PRIMITIVE_TOPOLOGY_LINE_STRIP),
               "conservativePointAndLineRasterization"));
    for (const VkPrimitiveTopology t : {VK_PRIMITIVE_TOPOLOGY_POINT_LIST, VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
                                        VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY, VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY})
        CHECK(Says(ValidateConservative(triangles, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.0f, t), "08892"));
    CHECK(ValidateConservative(triangles, VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.0f, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN).empty());
    // every rule broken at once: each its own problem
    CHECK(ValidateConservative(none, VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT, 0.0f, VK_PRIMITIVE_TOPOLOGY_LINE_LIST).size() == 3u);
}

FRG_TEST("The state carries the mode and the extra size",
         "The sType must be VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT "
         "(VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-sType-sType), and a mode left at 0 is DISABLED: "
         "nothing conservative at all.",
         "sType VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT, no pNext, no flags.")
{
    const VkPipelineRasterizationConservativeStateCreateInfoEXT s =
        ConservativeState(VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT, 0.5f);
    CHECK(s.sType == VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT);
    CHECK(s.pNext == nullptr);
    CHECK(s.flags == 0u);
    CHECK(s.conservativeRasterizationMode == VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT);
    CHECK(s.extraPrimitiveOverestimationSize == 0.5f);
}

} // TEST_SUITE
