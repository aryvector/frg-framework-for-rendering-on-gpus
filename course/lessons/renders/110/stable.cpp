// Lesson 110, Step 8's stable-sort rule: the test's two inputs (Test110CommandTally.cpp, "Sorting keeps equal objects in
// their original order") sorted with the answer's comparison, by std::stable_sort and by std::sort.
#include <Profiling/CommandTally.hpp>

#include <algorithm>
#include <cstdio>

using namespace FRG::Profiling;

namespace
{
bool Before(const ObjectDraw& a, const ObjectDraw& b)
{
    return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;
}
// Neighbours of one material whose object numbers do not increase: what the test's 200-object check counts.
size_t OutOfOrder(const std::vector<ObjectDraw>& s)
{
    size_t n = 0u;
    for (size_t k = 1; k < s.size(); ++k)
        if (s[k].material == s[k - 1].material && !(s[k - 1].object < s[k].object)) ++n;
    return n;
}
void Show(const char* name, bool stable)
{
    std::vector<ObjectDraw> four{{7u, 1u, 0u}, {3u, 0u, 0u}, {9u, 1u, 0u}, {2u, 1u, 0u}};
    std::vector<ObjectDraw> many;
    for (uint32_t i = 0; i < 200u; ++i) many.push_back({i, (i * 7u) % 2u, 0u});
    if (stable) { std::stable_sort(four.begin(), four.end(), Before); std::stable_sort(many.begin(), many.end(), Before); }
    else { std::sort(four.begin(), four.end(), Before); std::sort(many.begin(), many.end(), Before); }
    std::printf("%-17s 4 objects: %u %u %u %u (the test wants 3 7 9 2); 200 objects: %zu neighbours out of order\n", name,
                four[0].object, four[1].object, four[2].object, four[3].object, OutOfOrder(many));
}
} // namespace

int main()
{
    Show("std::stable_sort:", true);
    Show("std::sort:", false);
    return 0;
}
