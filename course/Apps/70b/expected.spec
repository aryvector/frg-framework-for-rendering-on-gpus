# Lesson 70, App B: a queue-ownership relay. The target is 512 x 512 (the default); two frames run, and the second is
# captured. Six laps a frame: lap j's rosette is the j-th ring from the outside. The expected colours are the reference
# app's on the course's GPU.
lesson L70b Async compute and its hazards: a queue-ownership relay
render size 512 512 compute
args --frames 2

pixel 5 5 rgb 11 16 38 tol 1
title The canvas is cleared to the night
why No rosette reaches pixel (5, 5): it is the canvas, 0B1026, which only the first lap's rendering gives it, with LOAD_OP_CLEAR. The canvas starts every frame in UNDEFINED; loaded instead of cleared, it is whatever was there.
hint Lap 0's colour attachment: loadOp CLEAR, clearValue Colour::FromHex(0x0B1026); the other laps LOAD, to draw over what the laps before drew.

pixel 41 256 rgb 255 107 107 tol 3
title The first lap's trail is drawn from the baton
why Pixel (41, 256) is on the outer ring, lap 0's trail, where it moves fastest: its colour, FF6B6B at full brightness, reaches the pixel only through the baton's colour part, read by the vertex input at binding 1. Another colour means the trail's colours were read from somewhere else in the baton.
hint vkCmdBindVertexBuffers with the baton twice: binding 0 at the trail's positions (byte 0), binding 1 at the trail's colours (byte 8192).

pixel 264 146 rgb 106 44 44 tol 3
title The trail is dim where it loops
why Pixel (264, 146) is in one of lap 0's small loops, where the curve moves slowly: the tint pass makes it 0.41 of the lap's colour. The brightness comes from the distance between the points either side, which other invocations wrote in the trace pass: the tint reads them after the event's wait. At full brightness, the tint did not use the speed.
hint bright = clamp(speed / (2.5 x 2 pi x LapSize(lap)), 0.25, 1), speed = |after - before| x 511 x 0.5, before and after the trail's positions at i - 1 and i + 1 (clamped to the curve's ends).

pixel 255 293 rgb 97 55 77 tol 3
title The innermost ring is the sixth lap's
why Pixel (255, 293) is in a loop of the innermost ring, lap 5's, its colour F28AC0 at 0.40. Each lap's command buffers push its own lap number: with one number for every lap, all six rosettes are one ring, and nothing is drawn here.
hint Push lap and laps (6) before the compute leg's dispatches; LapSize(lap) = 0.42 x (1 - 0.13 x lap).

pixel 405 400 rgb 89 37 37 tol 3
title Each lap has its echo
why Pixel (405, 400) is on lap 0's echo, the same rosette turned by a twelfth of a turn, 0.35 of the lap's colour: only the second draw of each graphics leg, from vertex 512, puts it there.
hint Two draws a lap, each of 512 vertices: the trail from vertex 0, the echo from vertex 512.
