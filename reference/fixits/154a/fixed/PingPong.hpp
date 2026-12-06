// A colleague's ping-pong bookkeeping for a filter that runs in passes, as Lesson 154's a-trous passes do: two buffers,
// ping and pong; pass 0 reads ping and writes pong, pass 1 reads pong and writes ping, and so on. The input starts in
// ping.
#pragma once

#include <cstdint>

namespace colleague
{

enum class Side { Ping, Pong };

// What pass `pass` reads, and what it writes.
inline Side Source(uint32_t pass) { return pass % 2u == 0u ? Side::Ping : Side::Pong; }
inline Side Destination(uint32_t pass) { return pass % 2u == 0u ? Side::Pong : Side::Ping; }

// Where the result is after `passes` passes.
inline Side Result(uint32_t passes) { return passes % 2u == 1u ? Side::Pong : Side::Ping; }   // the last pass wrote here

} // namespace colleague
