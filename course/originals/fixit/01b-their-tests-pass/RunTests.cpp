#include "Check.hpp"
int main()
{
    int failed = 0;
    for (const TestEntry& t : Tests()) {
        int f = 0; t.body(f);
        std::printf("  %s %s\n", f ? "FAIL" : "pass", t.name);
        failed += f ? 1 : 0;
    }
    return failed ? 1 : 0;
}
