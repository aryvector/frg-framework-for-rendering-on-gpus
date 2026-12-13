// Lesson 74, Step 9: does the order of the two questions in DesiredMip's loop matter? Built and run by probes.py.
// First: whether the next level exists, then its size. Second: its size, then whether it exists.
#include <algorithm>
#include <cstdint>
#include <cstdio>

uint32_t First(uint32_t pixels, uint32_t base, uint32_t levels)
{
    if (levels == 0u) return 0u;
    uint32_t level = 0u;
    while (level + 1u < levels && std::max(base >> (level + 1u), 1u) >= pixels) ++level;
    return level;
}

uint32_t Second(uint32_t pixels, uint32_t base, uint32_t levels)
{
    if (levels == 0u) return 0u;
    uint32_t level = 0u;
    while (std::max(base >> (level + 1u), 1u) >= pixels && level + 1u < levels) ++level;
    return level;
}

int main()
{
    unsigned long long cases = 0u, differ = 0u;
    for (uint32_t levels = 0u; levels <= 31u; ++levels)
        for (uint32_t base : {1u, 2u, 3u, 100u, 1000u, 2048u, 4096u, 65535u, 1u << 30})
            for (uint32_t pixels = 0u; pixels <= 5000u; ++pixels)
            {
                ++cases;
                if (First(pixels, base, levels) != Second(pixels, base, levels)) ++differ;
            }
    std::printf("up to 31 levels: cases %llu, answers that differ %llu\n", cases, differ);
    volatile uint32_t pixels = 1u, base = 1u << 31, levels = 32u;   // the largest image a 32-bit size allows
    std::printf("32 levels, existence asked first: level %u\n", First(pixels, base, levels));
    std::fflush(stdout);
    std::printf("32 levels, the size asked first: level %u\n", Second(pixels, base, levels));
    return 0;
}
