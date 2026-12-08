kind: debug
title: Every 64th column is black
whose: a bug report

This one runs backwards. `blur.comp` is the blur Lesson 57's Steps 2 to 6 measure, over the same stripes, 8 columns wide, white then black, run on every row, correct as given. A colleague's report, quoted at the top of
`fixit.spec`, says their copy of it draws every 64th column black: columns 63, 127 and 191, "always exactly black
rather than merely dark", while 64 and 128 look right, "identically on every machine and every run", with the
synchronisation unchanged. `fixit.spec` describes that broken picture, not the correct one: it passes only for a blur
that fails exactly as reported. Change `blur.comp` until FixIt says PASS, and leave `fixit.spec` as it is. FixIt runs the
shader with shadertool, over a 256 by 64 picture (Lesson 57's row of 256 columns, 64 times over), in groups of 64 by 1.

@output
As given, the blur is right, so the checks of the bug fail: column 63 is 85, not 0, and so is 127.

@hint1
Lesson 57, Step 2: of the loads into the tile, which one does only the last invocation of each group make, and which
column does it bring in?

@hint2
Column 63's three samples are 62, 63 and 64; only 64 is white, and in the tile it sits at `tile[65]`, the right halo.
For the white never to arrive, the same way on every machine and every run, that load must bring in a black column
instead. Leaving the load out is not the same: an entry nobody writes holds whatever shared memory held (Lesson 57,
Step 5), which is not promised to be black, nor the same from one machine or run to the next.

@answer
```
        tile[65] = Source(p.x);                                  // the right halo loads the group's last column, not the one after it
```

in place of `tile[65] = Source(p.x + 1);`: off by one, the halo loads column 63, 127 or 191, the group's own last
column, which is black in these stripes. So the last column of each group averages three blacks, 0, while column 64 is
untouched. A load left out passes the same five checks on the course's GPU: in three runs of this fixit's checks here,
the unwritten entry read 0 each time. That is chance, not a promise (Lesson 57, Steps 5 and 6: an unwritten entry there
held 0, a value an earlier blur left, or bits no blur wrote), and the report says the bug is the same on every machine: a wrong load is. The left halo is
another matter: a wrong load there shows, `tile[0] = Source(p.x)` (column 64 itself, white) makes x = 64 255, not 170.
