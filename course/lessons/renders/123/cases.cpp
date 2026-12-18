// Lesson 123: the answer's ValidateSbt and FillSbt on the layouts of make.out's cases 3 to 7 (no GPU used). Run: python cases.py <your course folder> > cases.out
#include <cstring>
#include <string>
#include <vector>
#include <cstdio>
#include <RayTracing/ShaderBindingTable.hpp>
using namespace FRG::RayTracing;
static void Say(const char* title, const std::vector<std::string>& p)
{
    std::printf("%s: %zu sentence(s)\n", title, p.size());
    for (const auto& s : p) std::printf("    %s\n", s.c_str());
}
int main()
{
    SbtLimits l; l.handleSize = 32u; l.handleAlignment = 16u; l.baseAlignment = 32u; l.maxStride = 16384u;
    const SbtLayout plan = PlanSbt(l, 1u, 3u, 0u);
    SbtLayout c3 = plan; c3.hit.stride = 64u; c3.hit.size = 192u;
    Say("case 3, hit traced at twice the stride", ValidateSbt(c3, l, 0x10000u));
    SbtLayout c4 = plan; c4.hit.size = 32u;
    Say("case 4, hit region one record", ValidateSbt(c4, l, 0x10000u));
    SbtLayout c5 = plan; c5.raygen.size = 64u;
    Say("case 5, ray generation size twice its stride", ValidateSbt(c5, l, 0x10000u));
    Say("case 6, table 16 bytes off", ValidateSbt(plan, l, 0x10010u));
    SbtLayout c7 = plan; c7.hit.stride = 16u; c7.hit.size = 64u; c7.totalSize = 128u;
    Say("case 7, hit records 16 apart", ValidateSbt(c7, l, 0x10000u));
    std::vector<std::byte> handles(5u * 32u, std::byte{1}), table(c7.totalSize);
    const uint32_t miss[] = {1u}, hit[] = {2u, 3u, 4u};
    std::printf("case 7, FillSbt: %s\n", FillSbt(table, c7, l, handles, 0u, miss, hit, {}) ? "true" : "false");
    std::vector<std::byte> t4(c4.totalSize);
    std::printf("case 4, FillSbt with three hit groups: %s\n", FillSbt(t4, c4, l, handles, 0u, miss, hit, {}) ? "true" : "false");
    // Controls: the same calls where nothing is wrong, so that a false above is the layout's and not the call's.
    const uint32_t oneHit[] = {2u};
    std::printf("case 4, FillSbt with one hit group: %s\n", FillSbt(t4, c4, l, handles, 0u, miss, oneHit, {}) ? "true" : "false");
    std::printf("case 7, FillSbt with one hit group: %s\n", FillSbt(table, c7, l, handles, 0u, miss, oneHit, {}) ? "true" : "false");
    std::vector<std::byte> t1(plan.totalSize);
    std::printf("case 1, the plan, FillSbt with three hit groups: %s\n", FillSbt(t1, plan, l, handles, 0u, miss, hit, {}) ? "true" : "false");
    Say("case 1, the plan", ValidateSbt(plan, l, 0x10000u));
    return 0;
}
