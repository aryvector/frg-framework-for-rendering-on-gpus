kind: debug
title: The whiter furnace comes out darker
whose: a colleague's Russian roulette

A colleague's `Roulette.hpp` plays Lesson 142's Russian roulette with the survival chance taken from the path's
throughput, as production path tracers do, at most 0.95: a path that carries little light is likely to end. `main.cpp`
averages 200,000 paths in two furnaces whose exact answer is 0.5, one with walls of albedo 0.5, one of 0.9, and passes
when both are within 1%. It needs no engine. Fix `Roulette.hpp`; leave `main.cpp` as it is.

@output
Both furnaces come out too dark: 0.4418 with albedo 0.5, and 0.2073, less than half the answer, with albedo 0.9, the
furnace whose walls are whiter.

@hint1
Lesson 142, Step 2: a path that goes on is divided by its chance of going on. What chance did the colleague's path have,
and what is it divided by?

@hint2
The chance is the throughput, at most 0.95, but the survivors are divided by 0.95 whatever it was. Past the third wall
the throughput is 0.125 with albedo 0.5, so a survivor carries 0.125 / 0.95 of what it should, and most of what comes
after the third wall is lost. The whiter furnace loses more because more of its light is there: 0.9^3 = 73% of it, where
albedo 0.5 puts 0.5^3 = 12.5% past the third wall. Divide by the chance the path really had.

@answer
```
            const double survive = std::min(kMostSurvival, throughput);
            if (NextFloat(state) >= survive) break;
            throughput /= survive;                       // divided by the chance it really had
```

Both furnaces now come out within 0.2% of 0.5: 0.5007 and 0.5007.
