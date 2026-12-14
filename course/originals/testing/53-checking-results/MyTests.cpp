// Lesson 53: your tests of ImageStats (subject/ImageStats.hpp). Write each body; keep each title as it is: the judge's
// report and the lesson's page name the tests by them. As shipped, every test checks nothing, so each passes and
// proves nothing:
// run JudgeTests.bat 53 to see what that misses.
#include "GpuKit.hpp"
#include "ImageStats.hpp"
#include "TestSupport.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

using namespace FRG::Core;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L53")
{

FRG_TEST("TonemapToUnorm8 writes the code nearest the exact one",
         "packUnorm4x8 is round(c x 255): the nearest code, and only at a tie may it go either way.",
         "The exact code r in double: how far from r may the GPU's code be, and what does its float arithmetic add? "
         "(Steps 3 and 8)")
{
    // your test
}

FRG_TEST("TonemapToUnorm8 writes 0 and 255 exactly at the ends",
         "Vulkan's conversion is exact at 0 and 1, and so is round(c x 255): a black that is 1 or a white that is 254 is a "
         "bug no tolerance should forgive.",
         "Values whose curve is 0 (0, and one too small to matter) and 1 (so large that x / (1 + x) is 1 in a float): "
         "0 and 255, exactly.")
{
    // your test
}

FRG_TEST("MeanOnGpu is as close as a sum in order can be",
         "A sum of n floats in order has an error bound worked out from arithmetic: a guessed tolerance can hide a bug.",
         "256 values; the exact mean in double; the bound of Step 4, worked out each run.")
{
    // your test
}

FRG_TEST("HistogramOnGpu counts every code exactly",
         "Counts are integers: one off is wrong, and every code, 0 and 255 too, must be counted where it belongs.",
         "Each code c from 0 to 255, (c % 7) + 1 times, in a known order: bin c must be (c % 7) + 1, exactly.")
{
    // your test
}

} // TEST_SUITE
