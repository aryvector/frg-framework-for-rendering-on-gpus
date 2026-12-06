// A colleague's sweep of Lesson 54's PlanUpload. It passes, and a bug goes through it. Fix MyTests.cpp; leave subject/
// and planted/ as they are. Run: FixIt.bat 54a.
#include "GpuKit.hpp"
#include "PlanUpload.hpp"
#include "TestSupport.hpp"
#include <Formats/Compressed.hpp>
#include <Formats/FormatTable.hpp>
#include <Resources/ImageView.hpp>
#include <Core/VkNames.hpp>

#include <string>

using namespace FRG::Core;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L54")
{

FRG_TEST("PlanUpload's levels follow one another, and the total is ImageBytes",
         "A total that is short leaves the last level reading past the buffer.",
         "Every format, several sizes, each image's whole chain: totalBytes is ImageBytes.")
{
    size_t bad = 0u, images = 0u;
    std::string first;
    for (const FormatInfo& f : AllFormats())
    {
        bool depthOrStencil = false;
        for (uint32_t i = 0; i < f.componentCount; ++i)
            depthOrStencil = depthOrStencil || f.components[i].name == 'D' || f.components[i].name == 'S';
        if (depthOrStencil) continue;   // their levels may be padded to 4 bytes: their total is ImageBytes plus that
        for (VkExtent2D size : {VkExtent2D{1u, 1u}, VkExtent2D{13u, 7u}, VkExtent2D{256u, 256u}})
        {
            ImageDesc d;
            d.format = f.format;
            d.extent = size;
            d.mipLevels = MipLevelCount(size);
            d.aspect = AspectFromFormat(f.format);
            Result<UploadPlan> plan = PlanUpload(d);
            Result<VkDeviceSize> bytes = ImageBytes(d);
            REQUIRE_MESSAGE((plan && bytes), NameOf(f.format));
            if (plan->totalBytes != *bytes && bad++ == 0u)
                first = std::string(NameOf(f.format)) + " " + std::to_string(size.width) + " x " + std::to_string(size.height);
            ++images;
        }
    }
    CHECK_MESSAGE(bad == 0u, bad << " of " << images << " images; the first: " << first);
}

} // TEST_SUITE
