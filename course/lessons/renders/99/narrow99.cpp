// Lesson 99, Step 8's hint: the offset of a map entry, written without a cast inside braces. Compiled by hand, only
// to an object (it is never run):
//   g++ -std=c++20 -c narrow99.cpp
//   clang++ -std=c++20 -c narrow99.cpp
//   x86_64-w64-mingw32-g++ -std=c++20 -I /opt/vulkan14/include -c narrow99.cpp   (-I: where the Vulkan headers are)
// What each said is in narrow99.out: g++ 13.3.0 and MinGW's g++ 13 warn, clang++ 18.1.3 refuses. MSVC was not tried.
// 22 November 2026.
#include <vulkan/vulkan.h>

#include <vector>

int main()
{
    std::vector<VkSpecializationMapEntry> entries;
    for (uint32_t i = 0; i < 8; ++i) entries.push_back({i, i * sizeof(VkBool32), sizeof(VkBool32)});
    return static_cast<int>(entries.size());
}
