// fixit 49a - the colleague's file. Fix this one.
// "A pixel read back is its components as numbers": PixelAt takes one texel's bytes apart with your Lesson 49
// ExtractComponents and turns each component into a number from 0 to 1, red first.
#pragma once
#include <Formats/Formats.hpp>

#include <span>

struct Pixel
{
    double red{0.0}, green{0.0}, blue{0.0}, alpha{1.0};
};

// One texel of a UNORM colour format, as numbers: DecodeTexel puts each component in the slot of its name.
inline Pixel PixelAt(VkFormat format, std::span<const std::byte> texel)
{
    const FRG::Core::Result<FRG::Formats::TexelValue> t = FRG::Formats::DecodeTexel(format, texel);
    if (!t)
        return Pixel{};   // a format DecodeTexel refuses (t.GetError() says why): opaque black, so the caller must check
                          // the format first; this colleague's code reads only UNORM colours.
    return Pixel{t->rgba[0], t->rgba[1], t->rgba[2], t->rgba[3]};
}
