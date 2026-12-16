kind: debug
title: The blur reads nothing
whose: a colleague's pass culler

A colleague's `Culler.hpp` finds the passes a frame needs "as the engine's `LivePasses` does, in one loop over each
pass's uses, not two". Their frame's blur, an in-place filter, reads an image that holds nothing. `main.cpp` describes
a frame of three passes, light, blur and tonemap, the blur declaring a read and a write of the lit image, and asks the
colleague's `Live` and your Lesson 98 `LivePasses` which passes run. It passes when they agree. It builds on your Lesson
98, so FixIt runs it only once `TestEngine.bat 98` has passed. Fix `Culler.hpp`; leave `main.cpp` as it is.

@output
The colleague's passes: blur and tonemap. `LivePasses`: light, blur and tonemap. The light pass, which makes what the
blur reads, is culled.

@hint1
Lesson 98, Step 4: in which order does the walk take a live pass's writes out and put its reads in?

@hint2
The blur declares its read first and its write second. In one loop the read goes in, then the write takes the lit image
out again: going on back, nothing needs the lit image, and the light pass is culled. Every write out first, then every
read in: the lit image is needed from before the blur, and the light pass runs.

@answer
```
        for (const FRG::FrameGraph::ResourceUse& u : passes[i].uses)   // first what it overwrites
            if (u.access == FRG::FrameGraph::Access::Write) needed.erase(u.resource);
        for (const FRG::FrameGraph::ResourceUse& u : passes[i].uses)   // then what it reads, needed from before it
            if (u.access != FRG::FrameGraph::Access::Write) needed.insert(u.resource);
```

Two loops, writes first. The order of a pass's declared uses then no longer decides what runs.
