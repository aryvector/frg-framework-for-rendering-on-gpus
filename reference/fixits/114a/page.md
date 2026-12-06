kind: debug
title: The arrows pile up at the centre
whose: a colleague's conversion

A colleague's `RowMajor.hpp` converts a column-major 4x4 matrix, as GLSL keeps it, into the 3x4 row-major matrix an
acceleration structure instance wants, for a tool that writes instance records. Every instance it writes sits at the
centre, turned the wrong way. `main.cpp` converts one transform, a turn of 90 degrees about z and then a move to
(5, 6, 7), prints the three rows it gets next to the rows it should get, and passes when they agree. It needs no
engine. Fix `RowMajor.hpp`; leave `main.cpp` as it is.

@output
Each of the colleague's rows is a column of the rotation, and the last column is zeros where 5, 6 and 7 should be.

@hint1
Lesson 114, Step 3: where in the sixteen floats is element (r, c), stored column by column?

@hint2
Column by column, column c starts at float c * 4, so element (r, c) is float c * 4 + r. The colleague reads r * 4 + c,
the first twelve floats in the order they lie: each row comes out as a column, so the rotation is transposed, and floats
12 to 14, the move, are never read. That is Step 3's mistake, which put all three arrows at the centre.

@answer
```
        for (int c = 0; c < 4; ++c) t.m[r][c] = columnMajor[c * 4 + r];
```

Row r, column c of the result is element (r, c) of the matrix: the rotation as it was, and the move in the last column.
