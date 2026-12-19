// childprobe.hpp's self-check program: selftest.py builds it (cl /W4 and TestEngine.bat's flags), runs it with one
// argument, and compares its output and errors with what they must be.
#include "childprobe.hpp"

#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace
{
int g_parentValue = 0;   // set by the parent before a probe; changed by a body (which the parent must not see)

void Report(unsigned long code, const void* address)
{
    std::printf("    report: exception 0x%08lX in %s\n", code, childprobe::ModuleOf(address).c_str());
}

void Fault()
{
    volatile int* p = nullptr;
    *p = 1;
}
} // namespace

int main(int argc, char** argv)
{
    std::printf("start, argument %s\n", argc > 1 ? argv[1] : "none");
    childprobe::Case("1. plain:", [&] {
        std::printf("    body ran, argument %s, CHILDPROBE %s\n", argc > 1 ? argv[1] : "none",
                    GetEnvironmentVariableA("CHILDPROBE", nullptr, 0) > 0 ? "set" : "not set");
        std::fprintf(stderr, "error line from probe 1\n");
    });
    g_parentValue = 7;
    childprobe::Case("2. the parent's state reaches the child; the child's does not come back:", [] {
        std::printf("    the child sees %d\n", g_parentValue);
        g_parentValue = 99;
    });
    std::printf("    the parent sees %d\n", g_parentValue);
    childprobe::Case("3. a hang, 1 s allowed:", [] {
        std::printf("    before the hang\n");
        std::fflush(stdout);
        Sleep(INFINITE);
    }, 1u);
    childprobe::Case("4. a null pointer written:", [] { Fault(); });
    childprobe::Case("5. an integer divided by zero:", [] {
        volatile int zero = 0;
        std::printf("    %d\n", 1 / zero);
    });
    childprobe::Case("6. abort():", [] { std::abort(); });
    childprobe::Case("7. a C++ exception nobody catches:", [] { throw std::runtime_error("x"); });
    childprobe::Case("8. OnCrash, then a null pointer written:", [] {
        childprobe::OnCrash(&Report);
        Fault();
    });
    const childprobe::Ended e9 = childprobe::Run([] { std::exit(3); }, 10u);
    std::printf("9. exit(3): the process %s\n", childprobe::How(e9).c_str());
    const childprobe::Ended e10 = childprobe::Run([] {}, 10u);
    std::printf("10. nothing: the process %s\n", childprobe::How(e10).c_str());
    Sleep(1500);   // main's own time before a probe does not count towards the probe's 1 s, in the child too
    childprobe::Case("11. a quick body, 1 s allowed, after 1.5 s of main:", [] { std::printf("    done\n"); }, 1u);
    const uint64_t total = childprobe::Meminfo("MemTotal"), avail = childprobe::Meminfo("MemAvailable");
    std::printf("14. Meminfo: total > available > 0: %s; other keys 0: %s\n", total > avail && avail > 0u ? "yes" : "no",
                childprobe::Meminfo("SwapTotal") == 0u ? "yes" : "no");
    setenv("CHILDPROBE_SELFTEST", "1", 1);
    setenv("CHILDPROBE_SELFTEST", "2", 0);
    char v[8] = {};
    GetEnvironmentVariableA("CHILDPROBE_SELFTEST", v, DWORD(sizeof v));
    childprobe::Case("15. setenv before a probe; the child sees it:", [&] {
        char c[8] = {};
        GetEnvironmentVariableA("CHILDPROBE_SELFTEST", c, DWORD(sizeof c));
        std::printf("    parent %s, child %s\n", v, c);
    });
    unsetenv("CHILDPROBE_SELFTEST");
    std::printf("16. unsetenv: %s\n", GetEnvironmentVariableA("CHILDPROBE_SELFTEST", nullptr, 0) == 0 ? "gone" : "still set");
    // One lambda in a loop, a turn the child skips (a branch on what differs between runs): what a port must avoid,
    // reported for each turn, never run as the wrong turn (without the title in the probe's name it would be).
    for (int i = 0; i < 3; ++i)
    {
        if (i == 0 && childprobe::InChild()) continue;
        const std::string title = "17. a loop's turn " + std::to_string(i) + " (the child skips turn 0):";
        childprobe::Case(title.c_str(), [i] { std::printf("    body of turn %d\n", i); });
    }
    if (!childprobe::InChild())   // a probe the run again does not reach: what a port must avoid, reported
        childprobe::Case("12. a probe only the parent meets:", [] { std::printf("    never printed\n"); });
    childprobe::Case("13. after it, every probe is off by one, and each is reported:", [] { std::printf("    never printed\n"); });
    if (!childprobe::InChild())   // the program's file renamed while it runs: CreateProcessA cannot start it again
    {
        char self[2 * MAX_PATH] = {};
        GetModuleFileNameA(nullptr, self, DWORD(sizeof self));
        const std::string moved = std::string(self) + ".moved";
        const bool renamed = MoveFileA(self, moved.c_str()) != 0;
        childprobe::Case("18. the program's file renamed, then a probe:", [] { std::printf("    never printed\n"); });
        if (renamed) MoveFileA(moved.c_str(), self);
    }
    std::printf("end\n");
    return 0;
}
