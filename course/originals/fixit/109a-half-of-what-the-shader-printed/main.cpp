// fixit 109a - "Half of what the shader printed." Run it, read what it reports, and fix Printf.hpp; leave main.cpp as it is.
// main.cpp gives the colleague's PrintedText two messages in the form layer 1.4.357 wrote in Lesson 109 (renders/make.out,
// case 3), one more in that form, and one whose printed words run over two lines, and compares what it reads with what
// the shaders printed. A line break is shown as \n, so that each message is one line of output.
#include "Printf.hpp"

#include <cstdio>
#include <string>

// The text with each line break written as \n.
static std::string Shown(const std::string& text)
{
    std::string out;
    for (const char c : text) out += c == '\n' ? std::string("\\n") : std::string(1, c);
    return out;
}

int main()
{
    struct Case { const char* message; const char* printed; };
    const Case cases[] = {
        {"vkQueueSubmit(): pSubmits[0] DebugPrintf:\ninvocation 0 wrote 0", "invocation 0 wrote 0"},
        {"vkQueueSubmit(): pSubmits[0] DebugPrintf:\ninvocation 3 wrote 21", "invocation 3 wrote 21"},
        {"vkQueueSubmit(): pSubmits[0] DebugPrintf:\ntile (2, 5) light 7", "tile (2, 5) light 7"},
        {"vkQueueSubmit(): pSubmits[0] DebugPrintf:\nlight 7\nof 9", "light 7\nof 9"},
    };
    int wrong = 0;
    for (const Case& c : cases)
    {
        const std::string read = colleague::PrintedText(c.message);
        const bool right = read == c.printed;
        wrong += right ? 0 : 1;
        std::printf("printed \"%s\", read \"%s\"%s\n", Shown(c.printed).c_str(), Shown(read).c_str(), right ? "" : "  <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 messages read wrong\n", wrong);
    return 1;
}
