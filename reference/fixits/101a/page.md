kind: debug
title: A good link is refused
whose: a colleague's link check

A colleague's `LinkCheck.hpp` checks a pipeline link before it is made, as Lesson 101's `ValidateLibraryLink` does:
the libraries must hold the four parts of a graphics pipeline between them, each exactly once. `main.cpp` asks it about
four links, two right and two not. It needs no engine. Fix `LinkCheck.hpp`; leave `main.cpp` as it is.

@output
The link of two libraries with two parts each is refused: "no library holds the vertex input part, and 3 more". The
other three verdicts are right, though the last is right for the wrong reasons: it too says that no library holds the
vertex input part.

@hint1
Lesson 101, Step 8: why does the check count `flags & bit` and not `flags == bit`?

@hint2
A library is made with one or more parts: a vertex input and its shaders together are one library with two part flags
set. The colleague counts a library as holding a part only when its flags are that part and nothing else, so a library
of two parts holds neither. What matters is whether the part's bit is among the flags.

@answer
```
            if ((flags & four[k]) != 0u) ++holders;   // a library may hold more than one part
```

All four verdicts are right, and the last one now for its real reason: the pre-rasterization part twice (the part a
vertex shader belongs to: `main.cpp` calls this link "the vertex shader part twice").
