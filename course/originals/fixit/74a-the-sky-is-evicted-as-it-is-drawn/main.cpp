// fixit 74a - "The sky, and one new texture a frame." Run it, read what it reports, and fix Streamer.hpp; leave main.cpp
// as it is.
// main.cpp runs a frame loop like Lesson 37's, with 2 frames in flight: frame k may start while frame k - 1 is still on
// the GPU. Each frame draws the sky, texture 0, and then one new texture, each of 100 bytes, in a budget of 300, through
// the colleague's Streamer. It passes when every draw has its texture and no texture is evicted while a frame that drew
// it may still be running.
#include "Streamer.hpp"

#include <cstdio>
#include <map>
#include <string>

int main()
{
    colleague::Streamer streamer;
    streamer.budget = 300u;
    streamer.framesInFlight = 2u;   // the frame loop's slots: Lesson 37
    std::map<uint32_t, uint64_t> lastDrawn;
    uint32_t tooEarly = 0u, missing = 0u;
    for (uint64_t frame = 1; frame <= 6u; ++frame)
    {
        streamer.evicted.clear();
        std::string line = "frame " + std::to_string(frame) + ":";
        for (uint32_t id : {0u, uint32_t(frame)})   // the sky, then this frame's new texture
        {
            if (!streamer.Draw(id, 100u, frame)) { ++missing; line += " texture " + std::to_string(id) + " not drawn;"; continue; }
            lastDrawn[id] = frame;
            line += " texture " + std::to_string(id) + " drawn;";
        }
        for (uint32_t e : streamer.evicted)
        {
            const bool running = lastDrawn[e] + streamer.framesInFlight > frame;
            line += " evicted " + std::to_string(e) + (running ? " (last drawn by frame " + std::to_string(lastDrawn[e]) + ")" : "") + ";";
            if (running) ++tooEarly;
        }
        std::printf("%s\n", line.c_str());
    }
    if (tooEarly == 0u && missing == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (tooEarly) why += std::to_string(tooEarly) + " textures evicted while a frame that drew them may still be running";
    if (missing) why += std::string(why.empty() ? "" : "; ") + std::to_string(missing) + " draws without their texture";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
