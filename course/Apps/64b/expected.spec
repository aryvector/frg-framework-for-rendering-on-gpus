# Lesson 64, App B: a wave sort of bars. 512 x 512; the picture, 512 x 468, lies at (0, 22): nine bands of 52 rows, band
# p at rows 22 + 52p to 73 + 52p: rows 0 to 47 of a band the bars (bar i in columns 2i and 2i + 1, its bottom on row 47),
# rows 48 and 49 the place each bar came from, as a grey. Band 0 is the bars as given, band p after pass p. Seed 64.
# Two frames: frame 1 checks what frame 0 sorted, and its capture shows the verdict.
lesson L64b Wave-level algorithms: a wave sort of bars
render size 512 512 compute
shader Shaders/bars.comp
args --frames 2

requires OpGroupNonUniformBallot
title Each pass counts with a ballot
why Where a key goes in a pass is a count of the keys before it whose bit is 0: one ballot of "my bit is 0" in each subgroup gives every invocation of it the mask, and the mask's bits give the counts. subgroupBallot compiles to OpGroupNonUniformBallot.
hint subgroupBallot(zero) in every invocation, then subgroupBallotExclusiveBitCount of it, and subgroupBallotBitCount from the elected invocation.

requires OpControlBarrier
title The passes wait at barriers
why A key moves to another invocation's place: every read of a pass must be done before any write, and every write before the next pass reads. barrier() holds every invocation of the group until all have reached it; it compiles to OpControlBarrier.
hint Two barriers in each pass: after the counts are written, and after the keys have moved. Both outside any if.

pixel 252 121 rgb 123 246 132 tol 0
title The first pass puts the even keys first, each set in its order
why Band 1 is the bars after the pass by bit 0. 126 of the 256 keys are even, so place 126 holds the first odd key: the key 123 that was at place 0, coloured (123, 246, 132). Split by another bit first, or with the odd keys in reverse order, another key is here.
hint A key whose bit is 1 goes after all the zeros: allZeros + (place - zerosBefore). The first pass is bit 0.

monotonic 485 r increasing from 0 to 511 rise 200
title The sorted bars never step down
why Row 485 is the bottom row of band 8, where every bar is drawn: its red is the key, so along the row it must never fall, and it must rise from the smallest key (1) to the largest (253). Too few passes, the passes in the wrong order, or a key moved before another was read, and somewhere it falls.
hint Eight passes, b from 0 to 7, the lowest bit first, with both barriers in each.

pixel 256 485 rgb 130 250 125 tol 0
title The sorted bars are the bars given: place 128 holds the key 130
why The keys only move: the sorted band has each key exactly as often as the given one. Place 128 of the CPU's sort holds 130, coloured (130, 250, 125). A pass that writes one key over another (the subgroups' counts written at the wrong entry, or a barrier left out) loses that key, and the keys after it shift.
hint Where a zero goes: its exclusive count in the subgroup, plus the counts of every subgroup before it, read after the barrier.

pixel 340 486 rgb 95 95 95 tol 0
title Equal keys keep the order they had: the first 171
why Five bars have the key 171; sorted, they are at places 170 to 174, and stability keeps them in the order they had: they came from places 95, 175, 222, 227 and 229. Row 486 shows where each bar came from as a grey: place 170 is 95.
hint Each pass is a stable split: among the zeros, and among the ones, a key's order is its count of the keys before it.

pixel 348 486 rgb 229 229 229 tol 0
title Equal keys keep the order they had: the last 171
why The last of the five 171s, at place 174, came from place 229. A split that is not stable can keep every key right and still put the 171s in another order: only the places show it.
hint The ones' place counts up: allZeros plus the ones before it, never allZeros plus the ones after it.

pixel 5 5 rgb 46 158 91 tol 0
title The GPU's sort is the CPU's stable sort
why The frame round the picture is the verdict of frame 1's check: green when every key and every place it came from, read back from the sorted buffer, equals the CPU's std::stable_sort of the same keys; red when any differs; grey before any check. Integers: they must be equal, exactly.
hint Frame 1 reads what frame 0 wrote, after its fence: Invalidate the buffer, then compare all 256 keys and all 256 places with the reference made in Setup.
