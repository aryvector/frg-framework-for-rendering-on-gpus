// fixit 109a - "Half of what the shader printed." Run it, read what it reports, and fix Printf.hpp; leave main.cpp as it is.
// main.cpp gives the colleague's PrintedText two messages in the form layer 1.3.275 wrote in Lesson 109, one more in
// that form, and one in which the shader itself printed a bar, and compares what it reads with what the shaders printed.
#include "Printf.hpp"

#include <cstdio>

int main()
{
    struct Case { const char* message; const char* printed; };
    const Case cases[] = {
        {"Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x76589099 | vkQueueSubmit():  invocation 0 wrote 0",
         "invocation 0 wrote 0"},
        {"Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x76589099 | vkQueueSubmit():  invocation 3 wrote 21",
         "invocation 3 wrote 21"},
        {"Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x76589099 | vkQueueSubmit():  tile (2, 5) light 7",
         "tile (2, 5) light 7"},
        {"Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x76589099 | vkQueueSubmit():  a | b",
         "a | b"},
    };
    int wrong = 0;
    for (const Case& c : cases)
    {
        const std::string read = colleague::PrintedText(c.message);
        const bool right = read == c.printed;
        wrong += right ? 0 : 1;
        std::printf("printed \"%s\", read \"%s\"%s\n", c.printed, read.c_str(), right ? "" : "  <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 messages read wrong\n", wrong);
    return 1;
}
