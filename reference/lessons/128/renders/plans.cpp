// Lesson 128: the plan for two frames of {copy, build, fragment trace, compute trace}, and what the engine's
// ValidateHybridBarriers says of it, and of the same plan changed as make.py's measurements change it.
// python plans.py <your course folder> > plans.out (it compiles this file with the answer's HybridFrame.cpp, and runs it)
#include <RayTracing/HybridFrame.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace FRG::RayTracing;

namespace
{
// A sentence, wrapped at 86 columns: the first line indented 4, the rest 6.
void Print(const std::string& text)
{
    std::string line = "    ";
    size_t pos = 0u;
    while (pos < text.size())
    {
        size_t space = text.find(' ', pos);
        if (space == std::string::npos) space = text.size();
        const std::string word = text.substr(pos, space - pos);
        if (line.size() + 1u + word.size() > 86u && line.find_first_not_of(' ') != std::string::npos)
        {
            std::printf("%s\n", line.c_str());
            line = "      ";
        }
        line += (line.find_first_not_of(' ') == std::string::npos ? "" : " ") + word;
        pos = space + 1u;
    }
    std::printf("%s\n", line.c_str());
}
} // namespace

int main()
{
    using S = HybridStep;
    const std::vector<HybridStep> steps = {S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute,
                                           S::WriteInstances, S::BuildTlas, S::TraceFromFragment, S::TraceFromCompute};
    const std::vector<HybridBarrier> plan = PlanHybridBarriers(steps);
    std::printf("the plan: %zu barriers, before steps", plan.size());
    for (const HybridBarrier& b : plan) std::printf(" %u", b.beforeStep);
    std::printf("\n");
    std::vector<HybridBarrier> stage = plan, access = plan, nowar = plan, none;
    for (HybridBarrier& b : stage)
        if (b.dst.stage & VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT)
            b.dst.stage = (b.dst.stage & ~VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT) | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
    for (HybridBarrier& b : access)
        if (b.dst.access == VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR) b.dst.access = VK_ACCESS_2_SHADER_READ_BIT;
    for (HybridBarrier& b : nowar)
        if (b.beforeStep == 5u) b.src.stage &= ~(VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    const struct { const char* name; const std::vector<HybridBarrier>* barriers; } cases[] = {
        {"1. the plan", &plan}, {"2. the ray tracing stage in place of the fragment stage", &stage},
        {"3. SHADER_READ in place of ACCELERATION_STRUCTURE_READ for the traces", &access},
        {"4. the rebuild not waiting for the traces before it", &nowar}, {"5. no barriers at all", &none}};
    for (const auto& c : cases)
    {
        const std::vector<std::string> problems = ValidateHybridBarriers(steps, *c.barriers);
        std::printf("%s: %zu problems\n", c.name, problems.size());
        for (const std::string& p : problems) Print(p);
    }
    return 0;
}
