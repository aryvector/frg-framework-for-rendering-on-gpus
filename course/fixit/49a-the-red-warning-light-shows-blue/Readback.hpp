// fixit 49a - the colleague's file. Fix this one.
// "A pixel read back is its components as numbers": PixelAt takes one texel's bytes apart with your Lesson 49
// ExtractComponents and turns each component into a number from 0 to 1, red first.
#pragma once
#include <Formats/Formats.hpp>

#include <array>
#include <span>

struct Pixel
{
    double red{0.0}, green{0.0}, blue{0.0}, alpha{1.0};
};

// One texel of a UNORM colour format, as numbers.
inline Pixel PixelAt(VkFormat format, std::span<const std::byte> texel)
{
    const FRG::Formats::FormatInfo& f = *FRG::Formats::FindFormat(format);
    const std::array<uint64_t, 4> raw = FRG::Formats::ExtractComponents(f, texel);
    double value[4] = {0.0, 0.0, 0.0, 1.0};
    for (uint32_t i = 0; i < f.componentCount; ++i)
        value[i] = double(raw[i]) / double((uint64_t{1} << f.components[i].bits) - 1u);
    return Pixel{value[0], value[1], value[2], value[3]};
}
