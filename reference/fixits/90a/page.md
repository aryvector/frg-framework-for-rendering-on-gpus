kind: debug
title: The wrong meshlets drawn
whose: a colleague's model of their task shader

A colleague models the last step of their task shader on the CPU in `Compaction.hpp`: the survivors written into the
payload, and the count `EmitMeshTasksEXT` is given. Mesh workgroup k then draws `payload.meshlets[k]`. `main.cpp` culls
sixteen meshlets three ways, compacts the survivors with `Compact`, and draws as the mesh workgroups would. It passes when
every frame draws exactly its visible meshlets. It needs nothing of your engine. Fix `Compaction.hpp`; leave `main.cpp`
as it is.

@output
Every frame launches as many mesh workgroups as it has survivors, and draws the wrong meshlets: mostly meshlet 0.

@hint1
Lesson 90, Steps 1 and 2: mesh workgroup k reads slot k. Which slots does `Compact` write, and which does a launch of 4 read?

@hint2
`Compact` writes each survivor at its own number, so the survivors of frame 0 sit in slots 5, 6, 9 and 10, and slots 0
to 3, which the four mesh workgroups read, were never written: 0. The count is right; the slots are not packed.

@answer
```
        p.meshlets[p.count++] = i;   // the next slot: atomicAdd on the count, on the GPU
```

In place of the two lines that wrote slot `i` and counted. Each survivor takes the next slot, as `atomicAdd` gives it
on the GPU, so slots 0 to count - 1 hold the survivors and the mesh workgroups draw exactly them.
