kind: debug
title: The red warning light shows blue
whose: a colleague's code

A colleague's `Readback.hpp` turns a pixel read back from the GPU into numbers: "a pixel read back is its components as
numbers". `PixelAt` takes one texel's bytes apart with your Lesson 49 `ExtractComponents` and turns each component into
a number from 0 to 1, red first. `main.cpp` clears a 1 by 1 image to the red of a warning light, (1, 0.1, 0.05, 1),
once in `R8G8B8A8_UNORM` and once in `B8G8R8A8_UNORM`, the format most swapchains use, copies each out and reads it
with `PixelAt`. It passes when both read as that red, to one step of 255, and the validation layer reports nothing. It
builds on your Lesson 49, so FixIt runs it only once `TestEngine 49` has passed. Fix `Readback.hpp`; leave `main.cpp`
as it is.

@output
The R8G8B8A8 image reads as the warning red. The B8G8R8A8 one holds the same colour, and reads as blue: red 0.051 and
blue 1.000, swapped.

@hint1
Lesson 49, Step 2: in a format that is not packed, which component is in the lowest address? And in what order does
`ExtractComponents` give them?

@hint2
`ExtractComponents` gives the components in the order of the format's name, so for B8G8R8A8 its first is blue.
`PixelAt` puts the first into `red` whatever its name is. Lesson 49's `DecodeTexel` puts each component into the slot
of its own name (Step 12), and converts it by its kind as well: an SRGB or SNORM image would be read wrongly by
`PixelAt` too.

@answer
```
inline Pixel PixelAt(VkFormat format, std::span<const std::byte> texel)
{
    const FRG::Core::Result<FRG::Formats::TexelValue> t = FRG::Formats::DecodeTexel(format, texel);
    if (!t)
        return Pixel{};   // a format DecodeTexel refuses (t.GetError() says why): opaque black
    return Pixel{t->rgba[0], t->rgba[1], t->rgba[2], t->rgba[3]};
}
```

Or keep `ExtractComponents` and place each value by `f.components[i].name`; but then every kind of component needs
its own conversion, which is what `DecodeTexel` already is.
