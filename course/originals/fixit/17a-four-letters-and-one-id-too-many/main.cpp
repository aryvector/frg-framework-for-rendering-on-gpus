// fixit 17a - "Tested on every shader we have." Run it, read what it reports, and fix EntryPoint.hpp.
// main.cpp reads two OpEntryPoint instructions: one from a compute shader compiled by glslangValidator (Lesson 17's
// compute module, word for word), whose entry point is "main", and one from a shader whose entry point is "lit".
#include "EntryPoint.hpp"
#include <cstdio>

static bool Check(const char* what, const EntryPoint& e, const char* name, std::vector<uint32_t> ids)
{
    std::printf("%s: name \"%s\", interface ids", what, e.name.c_str());
    for (uint32_t id : e.interface) std::printf(" %%%u", id);
    std::printf("\n");
    const bool ok = e.name == name && e.interface == ids;
    if (!ok) {
        std::printf("  expected \"%s\" and", name);
        for (uint32_t id : ids) std::printf(" %%%u", id);
        std::printf("\n");
    }
    return ok;
}

int main()
{
    // OpEntryPoint GLCompute %4 "main" %11 %19 %26 %33: 9 words.
    const uint32_t compute[] = {0x0009000fu, 5u, 4u, 0x6e69616du, 0x00000000u, 11u, 19u, 26u, 33u};
    // OpEntryPoint Fragment %4 "lit" %9 %12: 6 words. "lit" and its 0 byte fill one word.
    const uint32_t fragment[] = {0x0006000fu, 4u, 4u, 0x0074696cu, 9u, 12u};
    bool ok = true;
    ok &= Check("compute", ReadEntryPoint(compute), "main", {11u, 19u, 26u, 33u});
    ok &= Check("fragment", ReadEntryPoint(fragment), "lit", {9u, 12u});
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
