// Lesson 54: your tests of PlanUpload (subject/PlanUpload.hpp). Write each body; keep each title as it is: the judge's
// report and the lesson's page name the tests by them. As shipped, every test checks nothing, so each passes and
// proves nothing: run JudgeTests.bat 54 to see what that misses.
#include "GpuKit.hpp"
#include "PlanUpload.hpp"
#include "TestSupport.hpp"
#include <Formats/Compressed.hpp>
#include <Formats/FormatSupport.hpp>
#include <Formats/FormatTable.hpp>
#include <Resources/ImageView.hpp>
#include <Core/VkNames.hpp>

#include <cstring>
#include <functional>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L54")
{

FRG_TEST("PlanUpload keeps every region to the copy rules, for every format",
         "A layout that is right for RGBA8 can break the copy rules for a 3-byte format or a depth one: only a sweep over "
         "the formats finds the one it breaks.",
         "Every format of the table (combined depth-stencil refused), the sizes, one and six layers, one level and all: "
         "CopyRegionProblems finds nothing, and a depth or stencil format's offsets are multiples of 4. Report the first "
         "image that fails, by name.")
{
    // your test
}

FRG_TEST("PlanUpload's levels follow one another, and the total is ImageBytes",
         "A level that starts early overwrites the one before it; a total that is short leaves the last level reading past "
         "the buffer. Both show only for some formats and some layer counts.",
         "Over the same sweep: each region starts at the end of the one before, rounded up to the rule (block size, or 4 for "
         "depth and stencil); totalBytes ends after the last; with no rounding, totalBytes is ImageBytes.")
{
    // your test
}

FRG_TEST("PlanUpload's extents are each level's, down to 1 x 1, for thin images too",
         "A level of no rows is a copy of nothing, and the validation layer is not always there to say so: the extent of "
         "every level is MipExtent's, never 0.",
         "Over the same sweep: each region's imageExtent is MipExtent of the image at its level, and its layers are all of "
         "them, from layer 0, with the format's aspect. On every size that is not square, halving without a floor reaches "
         "0 on the shorter side at the last levels; on the thin ones, 64 x 1, 1 x 64 and 256 x 4, from level 1 or 3.")
{
    // your test
}

FRG_TEST("A sample of formats goes to the GPU and back unchanged, every level",
         "The CPU sweep checks the plan against the rules as this course reads them; the GPU, with the validation layer, "
         "is the rules themselves. A few images, one of each kind, are enough to make them agree.",
         "One format of each block size 1, 2, 3, 4, 8, 12 and 16 bytes and of each kind (BC1 and BC7; D16, S8), 13 x 7 with its "
         "whole chain and 2 layers: ask CheckImageSupport first and leave out what the device cannot make; check the plan "
         "(whole levels, inside its buffer, the copy rules) before any copy; copy random bytes in with the plan's regions "
         "and out again, and compare.")
{
    // your test
}

} // TEST_SUITE
