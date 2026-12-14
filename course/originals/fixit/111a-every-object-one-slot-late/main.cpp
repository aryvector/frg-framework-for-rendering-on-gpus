// fixit 111a - "Every object one slot late." Run it, read what it reports, and fix Rank.hpp; leave main.cpp as it is.
// main.cpp has six objects, five visible, of two materials and two meshes, ranks each visible one with the colleague's
// Rank, and compares the list that makes with a stable sort of the same objects. It passes when the two lists agree.
#include "Rank.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

int main()
{
    using colleague::Object;
    const std::vector<Object> objects = {{1u, 1u, 0u}, {1u, 0u, 17u}, {0u, 0u, 0u}, {1u, 0u, 17u}, {1u, 1u, 0u}, {1u, 0u, 1u}};
    std::vector<int> theirs(objects.size(), -1), sorted;
    for (uint32_t o = 0; o < objects.size(); ++o)
        if (objects[o].visible)
        {
            const uint32_t r = colleague::Rank(objects, o);
            if (r < theirs.size()) theirs[r] = int(o);
            sorted.push_back(int(o));
        }
    std::stable_sort(sorted.begin(), sorted.end(), [&](int a, int b) { return colleague::Key(objects[a]) < colleague::Key(objects[b]); });
    std::string a, b;
    for (size_t s = 0; s < theirs.size(); ++s)
    {
        a += theirs[s] < 0 ? " -" : " " + std::to_string(theirs[s]);
        b += s < sorted.size() ? " " + std::to_string(sorted[s]) : " -";
    }
    std::printf("slots by the colleague's ranks:%s\n", a.c_str());
    std::printf("slots by a stable sort:        %s\n", b.c_str());
    if (a == b) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: the lists differ\n");
    return 1;
}
