// Step 11's cell key built from a uint32_t column, as a learner might: column << 32 | row.
//     cl /nologo /std:c++20 shift32.cpp && shift32 > shift32.out      (no /O: unoptimised; a VS Developer prompt)
#include <cstdint>
#include <cstdio>
#include <set>
int main(int argc, char**)
{
    const unsigned s = 31u + unsigned(argc);                 // 32, not a constant, as in a loop's cell key
    std::set<uint64_t> cells;
    for (uint32_t column = 0; column < 4u; ++column)         // the 4 x 4 grid: columns 0..3, rows 0..3, 16 cells
        for (uint32_t row = 0; row < 4u; ++row) cells.insert(uint64_t(column << s | row));
    std::printf("uint32_t column << 32: %zu distinct keys for 16 cells\n", cells.size());
    cells.clear();
    for (uint64_t column = 0; column < 4u; ++column)
        for (uint64_t row = 0; row < 4u; ++row) cells.insert(column << s | row);
    std::printf("uint64_t column << 32: %zu distinct keys for 16 cells\n", cells.size());
}
