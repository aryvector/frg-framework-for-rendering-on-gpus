kind: debug
title: The sky is evicted as it is drawn
whose: a colleague's streamer

A colleague's `Streamer.hpp` makes a texture resident for each draw, and makes room with your Lesson 74
`ChooseEvictions`. `main.cpp` runs a frame loop with 2 frames in flight: each frame draws the sky, texture 0, and one
new texture, 100 bytes each, in a budget of 300. It passes when every draw has its texture and no texture is evicted
while a frame that drew it may still be running. It builds on your Lesson 74, so FixIt runs it only once
`TestEngine.bat 74` has passed. Fix `Streamer.hpp`; leave `main.cpp` as it is.

@output
Frame 3 evicts the sky, which frame 3 has just drawn; frame 6 does it again.

@hint1
Lesson 74, Step 4: what does `ChooseEvictions` use to decide that an item is in flight? Then: when does the colleague's
`Draw` change that number?

@hint2
`lastUsedFrame` says when an item was last used, and it is the only thing that says so. The colleague sets it when a
texture is loaded and never again, so the sky, loaded in frame 1 and drawn in every frame since, looks to
`ChooseEvictions` like the oldest texture there is, and out of flight from frame 3 on.

@answer
```
        for (FRG::GpuMemory::Streamable& s : resident)
            if (s.id == id)
            {
                s.lastUsedFrame = frame;   // used by this frame: in flight until this frame is done
                return true;
            }
```

A texture already resident is used by this frame too: its `lastUsedFrame` is this frame, so it stays in flight for
the frames in flight after it, and the least recently used texture is the one no frame has drawn for longest.
