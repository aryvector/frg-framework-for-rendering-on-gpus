kind: debug
title: The normals come back black
whose: a colleague's normal packing

A colleague's `Normals.hpp` halves a G-buffer's normal: "an RGBA8 UNORM target in place of RGBA16F, 4 bytes a pixel in
place of 8". `Pack` is what the first pass writes, `Unpack` what the lighting pass makes of what the target holds.
`main.cpp` takes Lesson 97's four layers' normals, writes each into what an RGBA8 UNORM target keeps of a value, held to 0
to 1 and rounded to 1/255, and reads it back. It passes when every normal comes back within 1 degree. It needs no
engine. Fix `Normals.hpp`; leave `main.cpp` as it is.

@output
Every normal wrong: each component below 0 came back 0. The grey and blue layers' normals came back of length 0, the
red and green ones short and pointing elsewhere.

@hint1
Lesson 97, Step 2: what did the course's GPU make of the normal written into RGBA8 UNORM, and why were most layers black?

@hint2
A UNORM target holds 0 to 1, and these normals point towards the camera, -1 in z. A value below 0 is held at 0. Move the
normal's -1 to 1 into 0 to 1 before writing, times 0.5 plus 0.5, and back after reading, times 2 less 1: 8 bits then keep
each component in steps of 2/255, each within 1/255 of the value written.

@answer
```
inline Vec3 Pack(Vec3 n) { return {n[0] * 0.5f + 0.5f, n[1] * 0.5f + 0.5f, n[2] * 0.5f + 0.5f}; }
inline Vec3 Unpack(Vec3 t) { return {t[0] * 2.0f - 1.0f, t[1] * 2.0f - 1.0f, t[2] * 2.0f - 1.0f}; }
```

Each normal now comes back within a degree, at half the bytes of RGBA16F. A signed format, RGBA8 SNORM, would hold -1 to 1
itself, on a GPU that can render to it: Vulkan does not require every GPU to (its table of formats every GPU must support
gives RGBA8 SNORM no colour attachment).
