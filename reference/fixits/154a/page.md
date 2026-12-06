kind: debug
title: Every result is one pass behind
whose: a colleague's ping-pong bookkeeping

A colleague's `PingPong.hpp` keeps track of two buffers, ping and pong, for a filter that runs in passes, as Lesson
154's a-trous passes do: pass 0 reads ping and writes pong, pass 1 reads pong and writes ping, and so on. `main.cpp`
runs a filter whose every pass adds 1 to each value, from 0 to 5 passes, and reads the result where `Result` says it
is: after n passes it must read n. Pong starts as -1, which no pass writes. It needs no engine. Fix `PingPong.hpp`;
leave `main.cpp` as it is.

@output
Every result is one pass behind: 3 passes read 2, 5 read 4. With no passes at all it reads -1, a buffer nothing wrote.

@hint1
Lesson 154, Step 8 gives the output pass the value 3 because three passes ran, and after an odd number the result is
in pong. Where does the colleague's `Result` look after an odd number?

@hint2
The result is wherever the last pass wrote. Pass `passes - 1` wrote its `Destination`: pong when `passes - 1` is even,
so when `passes` is odd. With no passes, nothing was written, and the input is still in ping. The colleague's `Result`
has the two sides the wrong way round, so it reads the buffer the last pass read from: the result of one pass fewer,
and with no passes, pong, which nothing ever wrote.

@answer
```
inline Side Result(uint32_t passes) { return passes % 2u == 1u ? Side::Pong : Side::Ping; }   // the last pass wrote here
```

All six results are right. Lesson 154's app tells its output pass the number of passes, 3, for the same reason.
