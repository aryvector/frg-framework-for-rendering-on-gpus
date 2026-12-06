// fixit 149a - "The NaN reservoir looks healthy." Run it, read what it reports, and fix Finite.hpp; leave main.cpp as it
// is. main.cpp makes five reservoirs the way a GPU makes them, the faults by arithmetic at run time, and asks of each
// whether its W and its weight sum are finite, as Lesson 149's first rule does. It passes when exactly the three faulty
// ones are found.
#include "Finite.hpp"

#include <cstdio>
#include <string>

// A number as text, a NaN as "NaN" on every compiler (the C libraries spell it differently, with a sign or without).
std::string Text(float x)
{
    if (x != x) return "NaN";                                       // only a NaN differs from itself
    char t[32];
    std::snprintf(t, sizeof t, "%g", double(x));
    return t;
}

int main()
{
    volatile float zero = 0.0f, big = 1e30f;                        // volatile: the compiler cannot work these out
    struct Reservoir { const char* what; float weightSum; float W; bool faulty; };
    const Reservoir rs[5] = {{"healthy", 2.0f, 0.5f, false},
                             {"W made by 0 / 0", 2.0f, zero / zero, true},
                             {"sum overflowed, 1e30 x 1e30", big * big, 0.5f, true},
                             {"W made by -1 / 0", 2.0f, -1.0f / zero, true},
                             {"empty", 0.0f, 0.0f, false}};
    int wrong = 0;
    for (const Reservoir& r : rs)
    {
        const bool found = !colleague::Finite(r.W) || !colleague::Finite(r.weightSum);
        const bool right = found == r.faulty;
        std::printf("%-30s sum %s, W %s: %s%s\n", r.what, Text(r.weightSum).c_str(), Text(r.W).c_str(), found ? "not finite" : "finite",
                    right ? "" : "  <- wrong");
        wrong += !right;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 5 reservoirs judged wrongly\n", wrong);
    return 1;
}
