# Lesson 107, App A: the draws inspected. The target is 512 x 512 (the default). The field, 384 x 384, is drawn from
# (64, 0): object i of the 8 x 8 grid has its centre at (88 + 48 column, 24 + 48 row), column i % 8, row i / 8. The two
# reports are at the bottom, each pixel a tile of 24: the test card's from (40, 400), the live one from (280, 400); tile
# (c, r) is command c, and row 0 the verdict, 1 the range, 2 the overlap, 3 the ids. The problems read back light the
# tiles down the left edge, tile k from (20, 72 + 32 k). RunApps runs the app with --mistake count: finding that
# mistake is the assignment. The picture is frame 1, the second of 2: its tiles are lit by frame 0's draws.
lesson L107a Debugging work the CPU never issued: the draws inspected
render size 512 512 compute
shader Shaders/check.comp
args --frames 2 --mistake count

requires OpImageWrite
title The report is written with imageStore
why One pixel a command and a rule: the check's whole result is the 8 x 4 image it writes, and imageStore compiles to OpImageWrite.
hint Every pixel of the report is written, one store each.

pixel 148 436 rgb 230 0 0 tol 3
title Test card: a range that runs past the instance list is caught
why Command 4 of the card draws instances 18 to 21 of a list of 20. The vertex shader would read two entries past the list's end, whatever memory follows it, and draw whichever objects those name.
hint Where the range ends, against the list's size.

pixel 100 436 rgb 0 204 0 tol 3
title Test card: a range ending exactly at the list's end is fine
why Command 2 of the card draws instances 15 to 19, the last five. Its end, 20, equals the list's size: inside the list. A strict less-than flags it: a false alarm on a correct command, and on the last command of every frame the generator gets right.
hint Where does a range end: on its last slot, or on the slot after it? An end equal to the list's size is inside.

pixel 124 412 rgb 0 204 0 tol 3
title Test card: an empty draw is never an error
why Command 3 of the card has no instances and a first instance past the end. It draws nothing and reads nothing, so it is valid, and culling makes empty draws all the time. Checking its range anyway flags it.
hint A command with instanceCount 0 passes the range check.

pixel 220 460 rgb 230 204 0 tol 3
title Test card: an overlap between commands that are not neighbours is caught
why Commands 1 and 7 of the card both draw instances 5 and 6, so those objects are drawn twice. Comparing each command only with its neighbours misses it, and commands 2 and 4's overlap too.
hint Compare each command with every other command.

pixel 76 460 rgb 230 204 0 tol 3
title Test card: both commands of an overlap are marked
why An overlap is between two commands; either could be the wrong one, so both are flagged for whoever reads the report.
hint Test each pair both ways, or mark both when one pair overlaps.

pixel 52 460 rgb 0 204 0 tol 3
title Test card: ranges that only touch share no slot
why Command 0 of the card draws slots 0 to 3 and command 1 starts at 4, where command 0's range ends: they touch, and share nothing. A generator lays its commands down one after another like this every frame. Counting an end as a shared slot flags command 0, and would flag almost every command of a real frame.
hint A range's end is the slot after its last: can a range that starts there share a slot with it?

pixel 196 484 rgb 204 0 204 tol 3
title Test card: an instance naming an object that does not exist is caught
why Command 6 of the card has object 70 among its instances, and there are 64. The vertex shader would read that object's centre from past the end of the objects.
hint What an id must be below: how many objects there are.

pixel 52 484 rgb 0 204 0 tol 3
title Test card: valid object ids are not flagged
why Command 0 of the card names objects 3, 17, 22 and 40, all below 64. Checking the ids against the instance list's size, 20, instead of the object count flags it.
hint The object count, not the list's size.

pixel 76 412 rgb 230 0 0 tol 3
title Test card: a command that breaks a rule gets a red verdict
why Command 1 of the card shares slots 5 and 6 with command 7. Row 0 is what a person reads first; a verdict that is never red hides every finding of the rows under it.
hint Row 0 says whether any of the three rules fails, in the range's red.

pixel 172 412 rgb 0 204 0 tol 3
title Test card: a correct command gets a clean verdict
why Command 5 of the card is empty and starts at slot 10, inside command 6's range: it draws no slot, so it shares none and breaks no rule. Testing an empty draw for overlap anyway flags it. A report that flags everything is as useless as one that flags nothing.
hint An empty draw draws no slot: can it share one?

pixel 196 460 rgb 0 204 0 tol 3
title Test card: an empty draw overlaps nothing, even inside another range
why Command 6 of the card draws slots 9 to 11, and no other command draws any of them: command 5, which starts at 10, is empty. Comparing command 6 with an empty command flags an overlap that is not there.
hint The other command of the pair may be the empty one.

pixel 148 484 rgb 0 204 0 tol 3
title Test card: command 4's ids, read inside the list, are fine
why Command 4 of the card runs two slots past the list of 20. Its ids inside the list, 63 and 12, are both below the 64 objects. Reading past the list makes them magenta: the two slots after it hold 0xFFFFFFFF, and in a buffer with no room past the list that read would be past the buffer, undefined. So does comparing the ids with the list's size, 20: 63 is not below 20.
hint Two questions: does the loop stop at the nearer of the range's end and the list's end, and is each id compared with the object count?

pixel 364 460 rgb 230 204 0 tol 3
title Live: the bad count is found on the command it runs into
why With --mistake count the generator writes command 1 with one instance too many: its range takes the first slot of the next range that is not empty, command 3's, and the object there is drawn twice, once in the wrong shape. The live report is the check run over what the generator wrote this frame: command 3's overlap must be yellow.
hint The live report's set: the report image at binding 0, the generator's own buffer at binding 1, and a barrier between the generator's writes and the check's reads.

pixel 316 412 rgb 230 0 0 tol 3
title Live: the command with the bad count gets a red verdict
why Command 1 is the one the generator got wrong. Its verdict, the first thing a person reads, must say so.
hint The check's dispatch for the live report comes after the generator's, in the same frame.

pixel 340 412 rgb 0 204 0 tol 3
title Live: the empty command between them is not flagged
why No pentagon touches the window, so command 2 is empty, and it starts where command 3 starts: inside command 1's too-long range. It draws nothing. A frame's real commands hold the same traps as the test card's.
hint Command 2 must be written, with an instance count of 0: a command the generator skips keeps whatever the buffer held.

pixel 388 436 rgb 0 204 0 tol 3
title Live: the last range ends at the list's end
why Command 4's range is the list's last eight slots: its end is the list's size, 32, which the generator writes into the header. A list size that is not the number of visible objects, or ranges that start one count late, turn this red.
hint listSize is the sum of the counts; each mesh's first instance is the sum of the counts of the meshes before it.

pixel 32 116 rgb 255 201 74 tol 3
title Read back: Lesson 93's check lists a second problem
why The draws of frame 0, read back from the buffer on the CPU, are given to ValidateGeneratedDraws: it lists two problems for this mistake, one slot in two ranges and an object in the range of a mesh that is not its own. The second tile is lit only if both are listed.
hint Read the buffer the frame after it was written: the framework has waited for that frame. The commands are the header's commandCount, the list its listSize.

pixel 32 148 rgb 31 42 56 tol 3
title Read back: and no third
why A third lit tile is a problem that is not there: a visible list that is not Lesson 85's test, a mesh range that is not the pool's, or a list read at the wrong place all make ValidateGeneratedDraws list more.
hint The CPU's visible objects use the same test as the shader, the bounds against the nearest point of the window; the meshes are the pool's ranges, in order.

pixel 136 168 rgb 199 146 234 tol 3
title Culling: an object across the window's edge is drawn
why Object 25's centre is 16 pixels outside the window, and its bounds, a circle of radius 21, reach into it. A test of the centre alone culls it: an object that vanishes while part of it can still be seen.
hint The distance from the centre to the window's nearest point, the centre clamped between the window's corners, against the radius.

pixel 136 72 rgb 11 22 34 tol 3
title Culling: an object past the window's corner is not
why Object 9 is 16 pixels outside the window on both axes: 22.6 from its corner, and its radius is 21. A test of the centre against the window grown by the radius keeps it, and draws what cannot be seen.
hint The nearest point of the window to this object is the window's corner.

pixel 88 168 rgb 11 22 34 tol 3
title Culling: an object far outside is not drawn
why Object 24 is a pentagon at the field's edge, 64 pixels from the window. If it is drawn, nothing was culled.
hint Only an object that passes the test is counted, and only a counted object is placed.

pixel 280 168 rgb 79 163 255 tol 3
title Generation: a hexagon is drawn as a hexagon
why Object 28 is a hexagon in the middle of the window. Its colour comes with its mesh's vertices, so it is blue only if its instance is in the hexagons' range of the list, and the hexagons' command starts at that range.
hint Count, then the prefix sum, then place: each mesh's first instance is the sum of the counts before it, and its objects are placed from there.

pixel 280 136 rgb 22 50 79 tol 3
title Generation: a triangle is drawn as a triangle
why Object 20 is a triangle, and this pixel is under its base: water. Drawn from another mesh's range, it would be covered by a shape with more sides.
hint The cursor that places a mesh's objects starts at the same slot as its command's first instance.
