// fixit 138a - "The big frame counts for too little." Run it, read what it reports, and fix Accumulator.hpp; leave
// main.cpp as it is. main.cpp folds in three runs of frames, each frame's estimate and its samples given, and passes
// when each average is the mean of every sample: each frame's estimate counted as many times as it has samples.
#include "Accumulator.hpp"

#include <cmath>
#include <cstdio>
#include <vector>

int main()
{
    struct Frame { double estimate; uint32_t samples; };
    const std::vector<std::vector<Frame>> runs = {
        {{0.40, 4}, {0.30, 4}, {0.35, 4}},                 // equal frames
        {{1.00, 4}, {5.00, 12}},                           // 12 samples after 4
        {{0.20, 4}, {0.60, 4}, {0.35, 16}, {0.30, 8}}};    // the GPU had time to spare
    int wrong = 0;
    for (size_t r = 0; r < runs.size(); ++r)
    {
        colleague::Accumulator a;
        double sum = 0.0, count = 0.0;
        for (const Frame& f : runs[r])
        {
            a.Add(f.estimate, f.samples);
            sum += f.estimate * f.samples;
            count += f.samples;
        }
        const bool right = std::fabs(a.average - sum / count) <= 1e-9;
        std::printf("run %zu: the average %.4f; the mean of every sample %.4f%s\n", r + 1, a.average, sum / count, right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the 3 runs %s wrong\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
