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
         "packUnorm4x8 is round(c x 255): the nearest code. A check of plus or minus one code passes a shader that "
         "truncates, wrong for every value whose exact code has a fraction of a half or more.",
         "The exact code r in double; the GPU's code must be within 0.5 of r, plus the float arithmetic's error: a few "
         "ULP of r, far less than a code.")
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
         "A sum of n floats in order is off by at most (n - 1) x 2u times the sum of their sizes, u = 2^-24 (each add "
         "under 1 ULP, either way): a bound from arithmetic, not a guess. A 1 percent tolerance would pass a mean divided "
         "by n - 1.",
         "256 values; the exact mean in double; the GPU's must be within (n - 1) x 2u times the mean of |x|, plus the "
         "division's 2.5 ULP.")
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
