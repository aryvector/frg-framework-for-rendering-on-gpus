// fixit 69a - "A frame recorded once and submitted every frame." Run it, read what it reports, and fix Frame.hpp;
// leave main.cpp as it is.
// main.cpp checks the colleague's event commands with your Lesson 69 CheckEventSteps, as a recording submitted more
// than once. It passes when nothing is reported.
#include "Frame.hpp"

#include <cstdio>
#include <string>
#include <vector>

int main()
{
    const std::vector<std::string> problems = FRG::Sync::CheckEventSteps(frame::EventSteps(), true);
    for (const std::string& p : problems)
        std::printf("CheckEventSteps: %s\n", p.c_str());
    if (problems.empty()) { std::printf("nothing reported\nPASS\n"); return 0; }
    std::printf("FAIL: %zu problem%s\n", problems.size(), problems.size() == 1 ? "" : "s");
    return 1;
}
