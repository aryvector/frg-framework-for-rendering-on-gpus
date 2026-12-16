kind: debug
title: Two targets, one pass, one memory
whose: a colleague's memory packer

A colleague's `Packer.hpp` plans memory for render targets "as the engine's `PlanAliases` does, without the sort, since
our frames list their targets in pass order anyway, and with a slot free again as soon as its last pass comes". It saves
more memory than the engine's plan. `main.cpp` packs Lesson 94's deferred frame with it and checks the plan with your
Lesson 94 `ValidateAliases`. It passes when nothing is reported. It builds on your Lesson 94, so FixIt runs it only once
`TestEngine.bat 94` has passed. Fix `Packer.hpp`; leave `main.cpp` as it is.

@output
A plan of 58060800 bytes in four slots, smaller than the engine's, and two pairs of targets that share a slot while both
are live: the occlusion with the albedo in pass 1, and with the lighting in pass 2.

@hint1
Lesson 94, Step 9: a target whose last pass is another's first. What does each of them do in that pass?

@hint2
In its last pass a target is still read, or still written; in its first pass the other is written. Both are live in
that pass, and in one memory the write lands on what is being read. A slot is free only when its last occupant's last
pass comes before the new target's first.

@answer
```
                if (!own[s] && busyUntil[s] < t.firstPass) slot = s;   // free after its last pass: in it, both are live
```

Strictly before. The memory the colleague saved was memory two targets were using at once.
