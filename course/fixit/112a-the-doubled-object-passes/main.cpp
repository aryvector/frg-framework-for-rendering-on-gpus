// fixit 112a - "The doubled object passes." Run it, read what it reports, and fix Verdict.hpp; leave main.cpp as it is.
// main.cpp has six objects, four visible, and a list of five in its own order: object 1 missing, object 2 drawn though
// culled, object 4 twice. It writes the colleague's verdict for each object next to the one Lesson 112's report gives.
// It passes when the two agree.
#include "Verdict.hpp"

#include <cstdio>
#include <string>
#include <vector>

int main()
{
    const std::vector<uint32_t> flags = {1u, 1u, 0u, 0u, 1u, 1u};
    const std::vector<uint32_t> list = {4u, 5u, 2u, 0u, 4u};
    const std::string want = "GRYGMG";
    std::string theirs;
    for (uint32_t o = 0; o < flags.size(); ++o) theirs += colleague::Verdict(flags, list, o);
    std::printf("G fine, R missing, Y drawn though culled, M drawn more than once\n");
    std::printf("the colleague's verdicts: %s\n", theirs.c_str());
    std::printf("Lesson 112's report:      %s\n", want.c_str());
    if (theirs == want) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: the verdicts differ\n");
    return 1;
}
