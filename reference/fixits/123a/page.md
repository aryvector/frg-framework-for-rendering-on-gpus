kind: debug
title: The second arrow runs the third hit group
whose: a colleague's hit region

A colleague's `Table.hpp` makes the hit region for a table of three hit records, one an arrow. The writer puts record
`k` at the hit offset plus `k` times `RecordStride`; the trace is given the region `HitRegion` returns. On a GPU with
32-byte handles, a handle alignment of 32 and a base alignment of 64, the second arrow runs the third hit group, and the
third arrow none. `main.cpp` asks, for each record offset, which byte the trace reads, the region's offset plus its
stride times the record offset, and passes when each reads its own record, inside the region. It needs no engine. Fix
`Table.hpp`; leave `main.cpp` as it is.

@output
Record offset 1 reads record 2, and record offset 2 reads past the records written.

@hint1
Lesson 123, Step 3: the table written at one stride and traced at another. Which stride did the writer use?

@hint2
The base alignment is what each region's start is a multiple of, not the distance between the records inside one. The
colleague gives the trace a stride of 64 for records written 32 apart, which is Step 3's mistake: every record offset
counts twice as far.

@answer
```
    const uint64_t stride = RecordStride(l);          // the stride the records were written at
```

The trace now counts in the stride the writer used: record offset 1 reads byte 160, record 1, and offset 2 reads byte
192, record 2, the last one inside the region.
