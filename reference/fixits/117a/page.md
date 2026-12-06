kind: debug
title: The grown head is refitted
whose: a colleague's frame decision

A colleague's `Mode.hpp` decides, for each frame of Lesson 117's sunflower, whether the head's bottom level is rebuilt
(mode `BUILD`) or refitted (mode `UPDATE`). Their first frame builds, and every frame after it refits, the frames
whose head grew too. `main.cpp` asks the colleague's function about App A's sixteen frames, 80 seeds and 80 more every
second frame up to 640, and keeps what the bottom level holds: a build holds the frame's seeds, and a refit keeps the
triangles of the last build. It passes when every frame's structure holds that frame's seeds, and every frame that
could refit does. It needs no engine. Fix `Mode.hpp`; leave `main.cpp` as it is.

@output
From frame 2 on, the structure still holds the first frame's 80 seeds: each growth was refitted, and a refit cannot add
a triangle.

@hint1
Lesson 117, Step 12: what can a refit not do, and what does `builtSeeds_` remember?

@hint2
An update keeps the triangles the structure was last built with: its primitive count "must have the same value which
was specified when srcAccelerationStructure was last built" (`VUID-vkCmdBuildAccelerationStructuresKHR-primitiveCount-03769`).
So a frame whose seeds differ from the last build's must rebuild. Rebuilding every frame is not the answer either: a
frame with the same seeds refits, which is the lesson's point.

@answer
```
    const bool grew = seeds != builtSeeds;
    if (grew) builtSeeds = seeds;
    return grew ? Mode::Build : Mode::Update;
```

The decision is a comparison with the seeds of the last build, not a question of whether anything was built yet. The
first frame needs no case of its own: `builtSeeds` starts at 0, so it differs, and frame 0 builds.
