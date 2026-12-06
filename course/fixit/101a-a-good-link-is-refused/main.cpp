// fixit 101a - "A good link is refused." Run it, read what it reports, and fix LinkCheck.hpp; leave main.cpp as it is.
// main.cpp asks the colleague's CheckLink about four links: two that are right and two that are not.
#include "LinkCheck.hpp"

#include <cstdio>

int main()
{
    using namespace colleague;
    struct Case { const char* name; std::vector<uint32_t> libraries; bool good; };
    const Case cases[] = {
        {"four libraries, one part each        ", {VertexInput, PreRasterization, FragmentShader, FragmentOutput}, true},
        {"two libraries, two parts each        ", {VertexInput | PreRasterization, FragmentShader | FragmentOutput}, true},
        {"three libraries, no fragment output  ", {VertexInput, PreRasterization, FragmentShader}, false},
        {"the vertex shader part twice         ", {VertexInput | PreRasterization, PreRasterization, FragmentShader | FragmentOutput}, false},
    };
    int wrong = 0;
    for (const Case& c : cases)
    {
        const std::vector<std::string> problems = CheckLink(c.libraries);
        const bool said = problems.empty();
        const bool right = said == c.good;
        wrong += right ? 0 : 1;
        std::printf("%s good: %-3s  colleague: %s%s\n", c.name, c.good ? "yes" : "no",
                    said ? "good" : (problems[0] + (problems.size() > 1 ? ", and " + std::to_string(problems.size() - 1) + " more" : "")).c_str(),
                    right ? "" : "  <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 links judged wrong\n", wrong);
    return 1;
}
