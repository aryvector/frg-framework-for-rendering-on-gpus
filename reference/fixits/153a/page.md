kind: debug
title: The picked values come out mirrored
whose: a colleague's matrix access

A colleague's `Layout.hpp` reads elements of row-major matrices and multiplies them, as Lesson 153's product does on the
CPU. `main.cpp` multiplies a 4 x 4 matrix A, element (r, c) = 10 r + c, by a B whose column c picks A's value c, the
identity: C must equal A exactly. It needs no engine. Fix `Layout.hpp`; leave
`main.cpp` as it is.

@output
C comes out as A mirrored across its diagonal: row 0 of C is 0, 10, 20, 30, where A's row 0 is 0, 1, 2, 3. The four
values on the diagonal are right; the other 12 are wrong.

@hint1
Lesson 153 keeps every matrix row-major: Step 2's figure loads a tile "row-major, 16 elements a row", Step 9 puts B's
element (term, 4 x look + channel) at `term * 16 + 4 * look + channel`, and App A's `grade.comp` reads
`a[row * 16u + k]`, element (row, k) at row x 16 + k. Where does the colleague's `At` look?

@hint2
In a row-major matrix the rows lie one after another, so moving one row on moves `columns` places, and one column on
moves one place: (row, col) is at `row * columns + col`. The colleague's `col * columns + row` is the column-major
address, so every read of A takes the element across the diagonal, and C is A transposed. B is the identity, the same
either way, which is why only A's mistake shows. A value read from the wrong place is wrong, not slightly off: that
is why such a mistake shows at once in a check of exact values.

@answer
```
inline float At(const std::vector<float>& m, int row, int col, int columns) { return m[row * columns + col]; }   // row by row
```

C now equals A in all 16 values. Lesson 153 measured the same mistake in its own shader: with B read transposed in
`grade.comp`, all six of App A's picture checks failed (Step 5, run a10).
