// Lesson 99, Step 7: what std::unique leaves after the end it returns. Built and run by hand, in a VS Developer prompt
// (MSVC 19.51):
//   cl /nologo /std:c++20 /EHsc unique99.cpp
//   unique99.exe > unique99.out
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
