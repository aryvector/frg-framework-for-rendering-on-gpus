// Lesson 10, Step 8: the command line of an app, declared once. Lines 9 to 16 are the page's code block.
#include <Core/Arguments.hpp>
#include <filesystem>
using namespace FRG::Core;

int main(int argc, char** argv)
{
    // ---- the page's block
const auto args = Arguments("shadows", "Traced shadows, from lesson 129")
    .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o')
    .AddOption("frames", "How many frames to render", 1).SetRange(1, 1000)
    .AddFlag("own", "Plan from this GPU's own measurements")
    .AddChoice("mistake", "Draw with a planted mistake", {"none", "stage", "access"}, "none")
    .ParseOrExit(argc, argv);

const int frames = args.Get<int>("frames");
    // ---- end of the page's block
    (void)frames;       // the app would render this many; here only the command line is shown
    return 0;
}
