kind: debug
title: Every result is one pass behind
whose: a colleague's ping-pong bookkeeping

A colleague's `PingPong.hpp` keeps track of two buffers, ping and pong, for a filter that runs in passes, each pass
reading one buffer and writing the other, as the a-trous passes of Lesson 154's Step 13 go between ping and pong,
with the two names the other way round: here pass 0 reads ping and writes pong, pass 1 reads pong and writes ping,
and so on. `main.cpp` runs a filter whose
every pass adds 1 to each value, from 0 to 5 passes, and reads the result where `Result` says it is: after n passes it
must read n. Pong starts as -1, which no pass writes. It needs no engine. Fix `PingPong.hpp`; leave `main.cpp` as it
is.

@output
Every result is one pass behind: 3 passes read 2, 5 read 4. With no passes at all it reads -1, a buffer nothing wrote.

@hint1
Lesson 154, Step 13 hands its compose the image the last filter pass wrote, and which image that is depends on the
number of passes. Here, after an odd number of passes the last one wrote pong. Where does the colleague's `Result`
look after an odd number?

@hint2
The result is wherever the last pass wrote. Pass `passes - 1` wrote its `Destination`: pong when `passes - 1` is even,
so when `passes` is odd. With no passes, nothing was written, and the input is still in ping. The colleague's `Result`
has the two sides the wrong way round, so it reads the buffer the last pass read from: the result of one pass fewer,
and with no passes, pong, which nothing ever wrote.

@answer
```
inline Side Result(uint32_t passes) { return passes % 2u == 1u ? Side::Pong : Side::Ping; }   // the last pass wrote here
```

All six results are right. Lesson 154's App A chooses what its compose reads by the number of filter passes for the
same reason (Step 13).
