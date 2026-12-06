kind: debug
title: The last object stays behind
whose: a colleague's range merge

A colleague's `Ranges.hpp` merges changed records into copy ranges for a streaming system: "the engine's `TakeUploads`
without the bits: a list of changed records in, copy ranges out, a gap of up to `maxGap` clean records copied over".
`main.cpp` has ten records of 16 bytes on the CPU, a source and a copy; records 3, 5 and 6 change in the source, and the
colleague's ranges, merged across one clean record, copy them. It passes when the copy matches the source. It needs no
engine. Fix `Ranges.hpp`; leave `main.cpp` as it is.

@output
One range, records 3 to 5; record 6 was never copied.

@hint1
Lesson 106, Step 8: when a stale object joins the last range, where does the range end?

@hint2
Merging 5 into a range that held 3 added one record's size, reaching to 4: the clean record in the gap took the place
of 5. Merging 6 added one more, reaching to 5. Each merge across a gap falls one record short for every clean record it
skipped. The range must reach the end of the record that joins it, whatever lay between.

@answer
```
            out.back().size = (uint64_t(r) + 1u) * recordSize - out.back().offset;   // to the end of this record
```

The size worked out from the record's end, not added to. With `maxGap` 0 the two are the same, which is why a test with
no gaps passes either way.
