kind: debug
title: The dispatch did no work
whose: a colleague's overlay

A colleague's `Hud.hpp` is a statistics overlay: one statistics query a frame, asked for the vertex shader's and the
compute shader's invocations, and the two numbers it shows from the query's values. `main.cpp` makes a pool of one
such query with your Lesson 81 `QueryPool::CreateStatistics`, runs a dispatch of 16 groups of 64 inside it and no draw,
and reads it with your `Read`. It passes when the overlay shows 1024 compute invocations and 0 vertex invocations, and
the validation layer reports nothing. It builds on your Lesson 81, so FixIt runs it only once `TestEngine.bat 81` has
passed. Fix `Hud.hpp`; leave `main.cpp` as it is.

@output
Vulkan wrote 0 and 1024; the overlay shows the dispatch doing no work and a vertex shader running 1024 times.

@hint1
Lesson 81, Step 3: in what order does a statistics query write its values? Then compare the two bits of
`kHudStatistics`.

@hint2
The values come in the order of their bits, lowest first, not in the order the program cares about them. The vertex
shader's bit, `0x4`, is below the compute shader's, `0x400`, so the vertex count is value 0 and the compute count value
1. The colleague reads them the other way round: writing the compute bit first in `kHudStatistics` changes nothing,
because an OR of two bits has no order, and the value is `0x404` either way.

@answer
```
inline uint64_t ComputeInvocations(const std::vector<uint64_t>& values)
{
    // Values come in the order of their bits, whatever the overlay is about: the compute bit is above the vertex one.
    return values[*FRG::Profiling::StatisticIndex(kHudStatistics, VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT)];
}
```

And `VertexInvocations` the same way with the vertex bit. `StatisticIndex` works the position out from the flags, so
the overlay stays right when a statistic is added below the ones it shows.
