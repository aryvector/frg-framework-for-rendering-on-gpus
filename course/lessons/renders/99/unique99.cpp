// Lesson 99, Step 7's hint: what std::unique leaves after the end it returns. Built and run by hand:
//   g++ -std=c++20 unique99.cpp -o unique99 && ./unique99 > unique99.out   (g++ 13.3.0, rerun 21 November 2026)
#include <algorithm>
#include <cstdio>
#include <vector>

int main()
{
    std::vector<int> v{1, 1, 2, 3};
    const auto end = std::unique(v.begin(), v.end());
    std::printf("kept:");
    for (auto it = v.begin(); it != end; ++it) std::printf(" %d", *it);
    std::printf("\nafter the end it returns:");
    for (auto it = end; it != v.end(); ++it) std::printf(" %d", *it);
    std::printf("\n");
}
