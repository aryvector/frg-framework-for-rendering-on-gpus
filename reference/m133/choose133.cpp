// Lesson 133: which occlusion setting fits each budget, planned by ChooseEffects from the course device's model.
#include <cstdio>
#include <cstdlib>
#include <RayTracing/TraceBudget.hpp>
using namespace FRG::RayTracing;
int main(int argc, char** argv) {
    const LinearCost model{0.31, 31.2};                               // fitted on the course's device, Lesson 133
    auto opt = [](const char* n, uint32_t rpp, double extra, double error) {
        EffectOption o; o.name = n; o.raysPerPixel = rpp; o.extraMs = extra; o.quality = rpp || extra ? 1.0 - error / 15.0 : 0.0; return o; };
    const std::vector<std::vector<EffectOption>> occlusion = {{
        opt("off", 0, 0.0, 0.0), opt("one ray", 1, 0.0, 14.73), opt("four rays", 4, 0.0, 6.16),
        opt("one ray, filtered", 1, 3.88, 3.11), opt("sixteen rays", 16, 0.0, 2.19)}};
    for (const auto& o : occlusion[0]) std::printf("  %-18s %6.2f ms   quality %.3f\n", o.name.c_str(), OptionMs(o, model, 128, 128), o.quality);
    const double only = argc > 1 ? std::atof(argv[1]) : -1.0;
    for (double budget : {1.0, 3.0, 6.0, 10.0}) {
        if (only >= 0 && budget != only) continue;
        const auto pick = ChooseEffects(occlusion, model, 128, 128, budget);
        std::printf("  budget %4.1f ms: %s\n", budget, pick ? occlusion[0][(*pick)[0]].name.c_str() : "nothing fits");
    }
}
