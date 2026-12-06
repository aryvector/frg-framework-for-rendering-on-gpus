kind: debug
title: With staging off, nothing is uploaded
whose: a colleague's code

The tools team checks every call with their own macro, `CHECK` in `Check.hpp`: a negative status returns from the
function at once. `Upload` uses it on both sides of an `if`, and once more after it, to mark the data resident. With
staging on, the program uploads twice, through the staging buffer and then by writing mapped memory as well; with
staging off, it uploads nothing at all. (The three upload functions only record their names in a string, so nothing
here depends on what staging is; Lesson 15 teaches it.) A third run makes the staging copy fail, and that one is
right: `Upload` returns -1 and stops. `main.cpp` runs all three and says what it expected. Find out why the first two
go wrong, and fix `Check.hpp`, not `main.cpp`: the macro is used all over their code, and every use of it has the
same problem. Keep the third run passing: a macro that no longer returns on a failure is not a fix.

@output

@hint1
A macro is pasted in as text before the compiler reads anything. Write `Upload` out by hand with both `CHECK`s
replaced by what they expand to, then read the `if`s and the `else` again. Lesson 10, Step 6 says what the engine's
macros are wrapped in, and why.

@hint2
Expanded, `Upload` reads `if (useStaging) if (const int status_ = (CopyThroughStaging()); status_ < 0) return status_;
else if (...WriteMapped()...) ...`. An `else` belongs to the nearest `if` without one, so it is the macro's own `if`
that gets the `else`: when staging succeeds, `WriteMapped` runs too, and when `useStaging` is false, the outer `if`
has no `else` left and neither upload runs. `FixIt.bat` compiles with MSVC 19.51 at `/W3`, which gives no warning
about it: the build's log, `build\fixit.log` in the fixit's folder, names only the files it compiled.

@answer
Make the macro one statement, as `FRG_CHECK` is:

```
#define CHECK(call)                                  \
    do {                                             \
        if (const int status_ = (call); status_ < 0) \
            return status_;                          \
    } while (false)
```

`do { ... } while (false)` runs its body exactly once, and it is a single statement that needs the `;` written after
`CHECK(...)`, so the caller's `else` can only belong to the caller's `if`. Braces alone, `{ if (...) return ...; }`,
are not enough: the `;` after `CHECK(...)` would then end the outer `if`, and the `else` after it would not compile.
Changing `main.cpp` to add braces round each `CHECK` would fix this one function and leave every other use as it was.
