// fixit 154a - "Every result is one pass behind." Run it, read what it reports, and fix PingPong.hpp; leave main.cpp as
// it is. main.cpp runs a filter whose every pass adds 1 to each value, 0 to 5 passes, through the colleague's ping-pong
// bookkeeping, and reads the result where Result says it is: after n passes every value must be n. The input, all 0, is
// in ping; pong starts as -1, a value no pass writes.
#include "PingPong.hpp"

#include <cstdio>
#include <vector>

int main()
{
    using colleague::Side;
    int wrong = 0;
    for (uint32_t passes = 0u; passes <= 5u; ++passes)
    {
        std::vector<float> ping(8u, 0.0f), pong(8u, -1.0f);
        auto buffer = [&](Side s) -> std::vector<float>& { return s == Side::Ping ? ping : pong; };
        for (uint32_t pass = 0u; pass < passes; ++pass)
        {
            const std::vector<float>& in = buffer(colleague::Source(pass));
            std::vector<float>& out = buffer(colleague::Destination(pass));
            for (size_t i = 0; i < in.size(); ++i) out[i] = in[i] + 1.0f;
        }
        const Side at = colleague::Result(passes);
        const float value = buffer(at)[0];
        const bool right = value == float(passes);
        wrong += right ? 0 : 1;
        std::printf("%u pass%s: the result read from %s: %2.0f%s\n", passes, passes == 1u ? "" : "es",
                    at == Side::Ping ? "ping" : "pong", double(value), right ? "" : "  <- wrong");
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 6 results wrong\n", wrong);
    return 1;
}
