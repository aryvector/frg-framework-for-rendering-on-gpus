kind: debug
title: The colours come out of step
whose: a colleague's shader

A colleague's `colours.comp` reads four colours by address, each 3 floats, 12 bytes, as the app writes them with a C++
struct of three floats, and packs each into an output, also by address. `main.cpp` makes a device with buffer device
addresses, `shaderInt64` and `scalarBlockLayout`, runs the shader with your engine, and checks the four colours. It
builds on your Lesson 55, so FixIt runs it only once `TestEngine.bat 55` has passed. Fix `colours.comp`; leave `main.cpp`
as it is.

@output
Colour 0 is right; colour 1 is red, colour 2 white, colour 3 black: each read starts further along the colours than the
one before it should.

@hint1
Lesson 75, Step 3: how many bytes does a `vec3` take in an array of a `std430` block, and how many does the app write
for each colour?

@hint2
In `std430` an array of `vec3` has a stride of 16 bytes: colour 1 is read from the 5th float, colour 2 from the 9th,
colour 3 from the 13th, past the 12 floats written. The app writes 12 bytes a colour. One of the two must change, and
`main.cpp` is not yours to change; the device has `scalarBlockLayout`.

@answer
```
#extension GL_EXT_scalar_block_layout : require
layout(buffer_reference, scalar) readonly buffer Colours { vec3 c[]; };   // 12 bytes a vec3, as the app writes them
```

In the `scalar` layout a `vec3` takes 12 bytes, in an array too, as the C++ struct does. A block reached by address is
the shader's word against the app's about what the bytes are: nothing compares the two.
