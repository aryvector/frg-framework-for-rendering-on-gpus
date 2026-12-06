/**
 * @file    Test49Formats.cpp
 * @brief   Lesson 49. Formats and their rules: normalized and small floats both ways, a texel's components, whole texels
 *          decoded and encoded, and checked against what the GPU writes and reads.
 */
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test49Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Formats/Formats.hpp>
#include <Resources/ImageView.hpp>
#include <Resources/Sampler.hpp>
#include <Core/VkNames.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Formats;
using namespace FRG::Descriptors;

TEST_SUITE("L49")
{

namespace
{
std::vector<std::byte> Bytes(std::initializer_list<int> b)
{
    std::vector<std::byte> v;
    for (int x : b) v.push_back(std::byte(uint8_t(x)));
    return v;
}
std::vector<std::byte> Word32(uint32_t w) { return Bytes({int(w & 0xFFu), int((w >> 8) & 0xFFu), int((w >> 16) & 0xFFu), int(w >> 24)}); }
std::vector<std::byte> Word16(uint32_t w) { return Bytes({int(w & 0xFFu), int((w >> 8) & 0xFFu)}); }
TexelValue Decode(VkFormat f, const std::vector<std::byte>& b)
{
    auto t = DecodeTexel(f, b);
    REQUIRE_MESSAGE(t, NameOf(f) << ": " << (t ? "" : t.GetError().Detail()));
    return *t;
}
} // namespace

FRG_TEST("UnormToFloat and FloatToUnorm map 0 to 2^b - 1 onto 0 to 1, and round trip",
         "A UNORM number is a fraction: 128 of 255 is 0.502, not 0.5. Writing a colour's bytes, and checking what a GPU "
         "stored, both need the exact rule.",
         "UnormToFloat is c / (2^b - 1), in double before the float. FloatToUnorm clamps to [0, 1] (NaN is 0), multiplies "
         "by 2^b - 1 and rounds to the nearest, a half up: 0.5 is 128 of 255.")
{
    CHECK(UnormToFloat(0u, 8u) == 0.0f);
    CHECK(UnormToFloat(255u, 8u) == 1.0f);
    CHECK(UnormToFloat(128u, 8u) == float(128.0 / 255.0));
    CHECK(UnormToFloat(65535u, 16u) == 1.0f);
    CHECK(UnormToFloat(3u, 2u) == 1.0f);
    CHECK(FloatToUnorm(0.5f, 8u) == 128u);
    CHECK(FloatToUnorm(-0.25f, 8u) == 0u);
    CHECK(FloatToUnorm(2.0f, 8u) == 255u);
    CHECK(FloatToUnorm(std::nanf(""), 8u) == 0u);
    CHECK(FloatToUnorm(1.0f, 16u) == 65535u);
    CHECK(FloatToUnorm(1.0f, 10u) == 1023u);
    bool trips = true;
    for (uint32_t c = 0u; c < 256u; ++c) trips = trips && FloatToUnorm(UnormToFloat(c, 8u), 8u) == c;
    for (uint32_t c = 0u; c < 1024u; ++c) trips = trips && FloatToUnorm(UnormToFloat(c, 10u), 10u) == c;
    CHECK_MESSAGE(trips, "a UNORM number does not come back from its float");
}

FRG_TEST("SnormToFloat and FloatToSnorm keep -1 to 1; the most negative reads as -1",
         "SNORM keeps a sign: normal maps' components, say. Two numbers read as -1, so -1 written back must be the "
         "symmetric one.",
         "SnormToFloat is max(c / (2^(b-1) - 1), -1): -128 and -127 of 8 bits are both -1. FloatToSnorm clamps to [-1, 1], "
         "multiplies by 2^(b-1) - 1 and rounds to the nearest, a half away from 0: -1 is -127, never -128.")
{
    CHECK(SnormToFloat(127, 8u) == 1.0f);
    CHECK(SnormToFloat(-127, 8u) == -1.0f);
    CHECK(SnormToFloat(-128, 8u) == -1.0f);
    CHECK(SnormToFloat(0, 8u) == 0.0f);
    CHECK(SnormToFloat(-32768, 16u) == -1.0f);
    CHECK(FloatToSnorm(-1.0f, 8u) == -127);
    CHECK(FloatToSnorm(-2.0f, 8u) == -127);
    CHECK(FloatToSnorm(0.5f, 8u) == 64);
    CHECK(FloatToSnorm(-0.5f, 8u) == -64);
    CHECK(FloatToSnorm(std::nanf(""), 8u) == 0);
    bool trips = true;
    for (int c = -127; c <= 127; ++c) trips = trips && FloatToSnorm(SnormToFloat(c, 8), 8u) == c;
    CHECK_MESSAGE(trips, "an SNORM number does not come back from its float");
}

FRG_TEST("SmallFloatToFloat reads half floats and the 10- and 11-bit floats",
         "16-bit floats are half the memory of 32-bit ones and hold HDR colour; 10- and 11-bit floats pack a colour in 32 "
         "bits. Their bits are an exponent and a mantissa, with no sign for the small ones.",
         "Bias 2^(e-1) - 1. Exponent 0: a denormal, mantissa / 2^m times 2^(1 - bias). All ones: infinity for a mantissa of "
         "0, NaN otherwise. Else (1 + mantissa / 2^m) times 2^(exponent - bias). The sign bit, when there is one, above them.")
{
    CHECK(SmallFloatToFloat(0x3C00u, 5u, 10u, true) == 1.0f);
    CHECK(SmallFloatToFloat(0xC000u, 5u, 10u, true) == -2.0f);
    CHECK(SmallFloatToFloat(0x7BFFu, 5u, 10u, true) == 65504.0f);
    CHECK(SmallFloatToFloat(0x0001u, 5u, 10u, true) == std::ldexp(1.0f, -24));
    CHECK(SmallFloatToFloat(0x0400u, 5u, 10u, true) == std::ldexp(1.0f, -14));
    CHECK(std::isinf(SmallFloatToFloat(0x7C00u, 5u, 10u, true)));
    CHECK(std::isnan(SmallFloatToFloat(0x7E00u, 5u, 10u, true)));
    CHECK(std::signbit(SmallFloatToFloat(0x8000u, 5u, 10u, true)));
    CHECK(SmallFloatToFloat(0x3C0u, 5u, 6u, false) == 1.0f);
    CHECK(SmallFloatToFloat(0x1E0u, 5u, 5u, false) == 1.0f);
    CHECK(SmallFloatToFloat(0x7BFu, 5u, 6u, false) == 65024.0f);
    CHECK(SmallFloatToFloat(0x3DFu, 5u, 5u, false) == 64512.0f);
}

FRG_TEST("FloatToSmallFloat rounds to nearest, ties to even; half floats round trip",
         "Writing an HDR texture's bytes is this conversion; a rounding a step off is a texture a step off, everywhere.",
         "Too large is infinity (65520 is a tie between 65504 and 65536, and goes to the even one: infinity). Too small is "
         "a denormal or 0: 2^-25 is a tie between 0 and 2^-24, and goes to 0. NaN stays NaN; without a sign, negative is 0.")
{
    CHECK(FloatToSmallFloat(1.0f, 5u, 10u, true) == 0x3C00u);
    CHECK(FloatToSmallFloat(-2.0f, 5u, 10u, true) == 0xC000u);
    CHECK(FloatToSmallFloat(65504.0f, 5u, 10u, true) == 0x7BFFu);
    CHECK(FloatToSmallFloat(65519.0f, 5u, 10u, true) == 0x7BFFu);
    CHECK(FloatToSmallFloat(65520.0f, 5u, 10u, true) == 0x7C00u);
    CHECK(FloatToSmallFloat(std::ldexp(1.0f, -24), 5u, 10u, true) == 0x0001u);
    CHECK(FloatToSmallFloat(std::ldexp(1.0f, -25), 5u, 10u, true) == 0x0000u);
    CHECK(FloatToSmallFloat(std::ldexp(3.0f, -25), 5u, 10u, true) == 0x0002u);
    CHECK(FloatToSmallFloat(1.0f + std::ldexp(1.0f, -11), 5u, 10u, true) == 0x3C00u);                     // a tie: to even
    CHECK(FloatToSmallFloat(1.0f + std::ldexp(3.0f, -11), 5u, 10u, true) == 0x3C02u);                     // a tie: to even
    CHECK(FloatToSmallFloat(std::ldexp(1.0f, -14) - std::ldexp(1.0f, -25), 5u, 10u, true) == 0x0400u);    // up to the smallest normal
    CHECK(FloatToSmallFloat(INFINITY, 5u, 10u, true) == 0x7C00u);
    CHECK(FloatToSmallFloat(-INFINITY, 5u, 10u, true) == 0xFC00u);
    CHECK(std::isnan(SmallFloatToFloat(FloatToSmallFloat(std::nanf(""), 5u, 10u, true), 5u, 10u, true)));
    CHECK(FloatToSmallFloat(-1.0f, 5u, 6u, false) == 0u);
    CHECK(FloatToSmallFloat(1.0f, 5u, 6u, false) == 0x3C0u);
    CHECK(FloatToSmallFloat(1e9f, 5u, 5u, false) == 0x3E0u);
    uint32_t wrong = 0u;
    for (uint32_t h = 0u; h < 65536u; ++h)
        if (((h >> 10) & 31u) != 31u || (h & 1023u) == 0u)
            wrong += FloatToSmallFloat(SmallFloatToFloat(h, 5u, 10u, true), 5u, 10u, true) != h;
    for (uint32_t h = 0u; h < 2048u; ++h)
        if (((h >> 6) & 31u) != 31u || (h & 63u) == 0u)
            wrong += FloatToSmallFloat(SmallFloatToFloat(h, 5u, 6u, false), 5u, 6u, false) != h;
    CHECK_MESSAGE(wrong == 0u, wrong << " half or 11-bit floats do not come back from their float");
}

FRG_TEST("ExtractComponents reads packed words top down, other formats by their bytes",
         "B8G8R8A8 starts with blue; A2B10G10R10 keeps red in its lowest bits; X8_D24's depth is the low 24 bits of 32. "
         "Reading them in the wrong order is a picture with its colours swapped, which looks almost right.",
         "Packed: read the word of packedBits, little-endian; the last component in the name is in its lowest bits, each "
         "one above the last. Otherwise each component's own bytes, in name order, little-endian.")
{
    const auto rgba = ExtractComponents(*FindFormat(VK_FORMAT_R8G8B8A8_UNORM), Bytes({1, 2, 3, 4}));
    CHECK((rgba[0] == 1u && rgba[1] == 2u && rgba[2] == 3u && rgba[3] == 4u));
    const auto bgra = ExtractComponents(*FindFormat(VK_FORMAT_B8G8R8A8_UNORM), Bytes({1, 2, 3, 4}));
    CHECK((bgra[0] == 1u && bgra[1] == 2u && bgra[2] == 3u && bgra[3] == 4u));
    const auto a2 = ExtractComponents(*FindFormat(VK_FORMAT_A2B10G10R10_UNORM_PACK32), Word32((3u << 30) | (1u << 20) | (2u << 10) | 1000u));
    CHECK((a2[0] == 3u && a2[1] == 1u && a2[2] == 2u && a2[3] == 1000u));
    const auto rgb565 = ExtractComponents(*FindFormat(VK_FORMAT_R5G6B5_UNORM_PACK16), Word16((31u << 11) | (5u << 5) | 7u));
    CHECK((rgb565[0] == 31u && rgb565[1] == 5u && rgb565[2] == 7u));
    const auto d24 = ExtractComponents(*FindFormat(VK_FORMAT_X8_D24_UNORM_PACK32), Word32(0xFF123456u));
    CHECK(d24[0] == 0x123456u);
    const auto r16g16 = ExtractComponents(*FindFormat(VK_FORMAT_R16G16_UINT), Bytes({0x34, 0x12, 0x78, 0x56}));
    CHECK((r16g16[0] == 0x1234u && r16g16[1] == 0x5678u));
    const auto r32 = ExtractComponents(*FindFormat(VK_FORMAT_R32_UINT), Bytes({0xFF, 0xFF, 0xFF, 0xFF}));
    CHECK(r32[0] == 0xFFFFFFFFu);
}

FRG_TEST("DecodeTexel reads each kind of component, in R, G, B, A order",
         "One function that reads any format's texel is what turns a read-back into numbers a test can check, whatever "
         "the format the GPU wrote.",
         "UNORM and SNORM as Step 9's conversions; USCALED and SSCALED and the integers as whole numbers, SINT sign-extended "
         "from its bits; floats by their size; SRGB's R, G and B decoded from the curve (Lesson 46), A not. Each into the "
         "slot of its name, so B8G8R8A8's first byte is blue; missing ones 0, alpha 1.")
{
    const TexelValue bgra = Decode(VK_FORMAT_B8G8R8A8_UNORM, Bytes({255, 0, 0, 255}));
    CHECK((bgra.rgba[0] == 0.0 && bgra.rgba[2] == 1.0 && bgra.rgba[3] == 1.0));
    const TexelValue srgb = Decode(VK_FORMAT_R8G8B8A8_SRGB, Bytes({188, 188, 188, 128}));
    CHECK(std::abs(srgb.rgba[0] - 0.5029) < 0.0005);
    CHECK(srgb.rgba[3] == 128.0 / 255.0);
    CHECK(Decode(VK_FORMAT_R8_SNORM, Bytes({0x81})).rgba[0] == -1.0);
    CHECK(Decode(VK_FORMAT_R8_SNORM, Bytes({0x80})).rgba[0] == -1.0);
    CHECK(Decode(VK_FORMAT_R8_SNORM, Bytes({0x7F})).rgba[0] == 1.0);
    CHECK(Decode(VK_FORMAT_R16_SINT, Bytes({0xFF, 0xFF})).rgba[0] == -1.0);
    CHECK(Decode(VK_FORMAT_R8_SSCALED, Bytes({0xFE})).rgba[0] == -2.0);
    CHECK(Decode(VK_FORMAT_R32_UINT, Bytes({0xFF, 0xFF, 0xFF, 0xFF})).rgba[0] == 4294967295.0);
    CHECK(Decode(VK_FORMAT_R16_SFLOAT, Word16(0x3C00u)).rgba[0] == 1.0);
    CHECK(Decode(VK_FORMAT_R32_SFLOAT, Word32(std::bit_cast<uint32_t>(0.1f))).rgba[0] == double(0.1f));
    const TexelValue r = Decode(VK_FORMAT_R8_UNORM, Bytes({51}));
    CHECK((r.rgba[0] == 0.2 && r.rgba[1] == 0.0 && r.rgba[2] == 0.0 && r.rgba[3] == 1.0));
    const TexelValue small = Decode(VK_FORMAT_B10G11R11_UFLOAT_PACK32, Word32((0x1E0u << 22) | (0x3C0u << 11) | 0x3C0u));
    CHECK((small.rgba[0] == 1.0 && small.rgba[1] == 1.0 && small.rgba[2] == 1.0));
    CHECK(Decode(VK_FORMAT_D16_UNORM, Word16(65535u)).rgba[0] == 1.0);
    CHECK(Decode(VK_FORMAT_X8_D24_UNORM_PACK32, Word32(0xFF000000u)).rgba[0] == 0.0);
    CHECK(Decode(VK_FORMAT_S8_UINT, Bytes({200})).rgba[0] == 200.0);
}

FRG_TEST("DecodeTexel and EncodeTexel refuse what they do not cover, saying why",
         "A test that reads a format this cannot decode must be told so, not handed numbers that mean nothing.",
         "NotSupported, naming the format, for compressed formats, E5B9G9R9's shared exponent, padded formats (R10X6), "
         "R16G16_S10_5_NV's fixed point, 64-bit integers, combined depth and stencil (naming the depth aspect's format, "
         "X8_D24_UNORM_PACK32 for D24), "
         "and formats the table lacks. InvalidArgument for a texel of the wrong size, too short or too long.")
{
    for (VkFormat f : {VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_E5B9G9R9_UFLOAT_PACK32, VK_FORMAT_R10X6_UNORM_PACK16, VK_FORMAT_R64_UINT, VK_FORMAT_D24_UNORM_S8_UINT,
                       VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_R16G16_S10_5_NV, VK_FORMAT_UNDEFINED, VK_FORMAT_G8_B8R8_2PLANE_420_UNORM})
    {
        const FormatInfo* info = FindFormat(f);
        const std::vector<std::byte> block(info ? info->blockBytes : 4u, std::byte{0});
        auto d = DecodeTexel(f, block);
        CHECK_MESSAGE(!d, NameOf(f) << " was decoded");
        if (!d) CHECK_MESSAGE(d.GetError().Code() == ErrorCode::NotSupported, NameOf(f) << ": " << d.GetError().Detail());
        if (!d && info) CHECK_MESSAGE(d.GetError().Detail().find(std::string(info->name)) != std::string::npos, d.GetError().Detail());
        auto e = EncodeTexel(f, TexelValue{});
        CHECK_MESSAGE(!e, NameOf(f) << " was encoded");
    }
    auto d24s8 = DecodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, std::vector<std::byte>(4u, std::byte{0}));
    if (!d24s8) CHECK_MESSAGE(d24s8.GetError().Detail().find("VK_FORMAT_X8_D24_UNORM_PACK32") != std::string::npos, d24s8.GetError().Detail());
    auto wrong = DecodeTexel(VK_FORMAT_R8G8B8A8_UNORM, Bytes({1, 2, 3}));
    REQUIRE(!wrong);
    CHECK(wrong.GetError().Code() == ErrorCode::InvalidArgument);
    auto longer = DecodeTexel(VK_FORMAT_R8G8B8A8_UNORM, Bytes({1, 2, 3, 4, 5}));
    REQUIRE(!longer);
    CHECK(longer.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(DecodeTexel(VK_FORMAT_R64_SFLOAT, std::vector<std::byte>(8u, std::byte{0})));
}

FRG_TEST("EncodeTexel writes what DecodeTexel reads, for every format it covers",
         "The two directions are one rule: a texel written and read back must be the same bytes, in every format, or "
         "one of them is wrong.",
         "Bytes of random texels decoded and encoded again must come back the same, for every uncompressed format the "
         "table has (but NaN floats and SNORM's most negative number, which have other bytes for the same value); a "
         "difference names the format. An integer outside a component's range is clamped to it: 300 as R8_UINT is 255, "
         "-300 as R8_SINT is -128, -5 as R8_UINT is 0. And 0.5 as R8_UNORM is 128: 127.5 rounded, a half up.")
{
    std::mt19937 random(49u);
    uint32_t formats = 0u, failures = 0u;
    std::string first;
    for (const FormatInfo& f : AllFormats())
    {
        if (!DecodeTexel(f.format, std::vector<std::byte>(f.blockBytes, std::byte{0}))) continue;
        ++formats;
        for (int k = 0; k < 64; ++k)
        {
            std::vector<std::byte> bytes(f.blockBytes);
            for (std::byte& b : bytes) b = std::byte(uint8_t(random()));
            const std::array<uint64_t, 4> raw = ExtractComponents(f, bytes);
            bool skip = false;
            uint32_t used = 0u;
            for (uint32_t i = 0; i < f.componentCount; ++i)
            {
                const FormatComponent& c = f.components[i];
                used += c.bits;
                if (c.numeric == NumericFormat::Snorm && raw[i] == (uint64_t(1) << (c.bits - 1u))) skip = true;
                if (c.numeric == NumericFormat::Sfloat || c.numeric == NumericFormat::Ufloat)
                {
                    const uint32_t m = c.bits == 32u ? 23u : c.bits == 64u ? 52u : c.bits == 16u ? 10u : c.bits - 5u;
                    const uint32_t e = c.bits == 32u ? 8u : c.bits == 64u ? 11u : 5u;
                    if (((raw[i] >> m) & ((uint64_t(1) << e) - 1u)) == (uint64_t(1) << e) - 1u && (raw[i] & ((uint64_t(1) << m) - 1u)) != 0u) skip = true;
                }
            }
            if (skip) continue;
            if (f.packedBits != 0u && used < f.packedBits)   // the bits no component has are written as 0
            {
                uint64_t word = 0;
                for (size_t i = 0; i < bytes.size(); ++i) word |= uint64_t(std::to_integer<uint8_t>(bytes[i])) << (8u * i);
                word &= (uint64_t(1) << used) - 1u;
                for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = std::byte(uint8_t(word >> (8u * i)));
            }
            auto value = DecodeTexel(f.format, bytes);
            auto again = value ? EncodeTexel(f.format, *value) : Result<std::vector<std::byte>>(value.GetError());
            if (!again || *again != bytes)
            {
                ++failures;
                if (first.empty()) first = std::string(f.name);
            }
        }
    }
    auto byteOf = [](VkFormat format, double v) {
        TexelValue t;
        t.rgba[0] = v;
        auto b = EncodeTexel(format, t);
        return b && b->size() == 1u ? std::to_integer<int>((*b)[0]) : -1;
    };
    CHECK_MESSAGE(byteOf(VK_FORMAT_R8_UINT, 300.0) == 255, "300 as R8_UINT gave the byte " << byteOf(VK_FORMAT_R8_UINT, 300.0));
    CHECK_MESSAGE(byteOf(VK_FORMAT_R8_SINT, -300.0) == 0x80, "-300 as R8_SINT gave the byte " << byteOf(VK_FORMAT_R8_SINT, -300.0));
    CHECK_MESSAGE(byteOf(VK_FORMAT_R8_UINT, -5.0) == 0, "-5 as R8_UINT gave the byte " << byteOf(VK_FORMAT_R8_UINT, -5.0));
    CHECK_MESSAGE(byteOf(VK_FORMAT_R8_UNORM, 0.5) == 128, "0.5 as R8_UNORM gave the byte " << byteOf(VK_FORMAT_R8_UNORM, 0.5) << ", not 128 (127.5, a half up)");
    MESSAGE("formats decoded and encoded: " << formats);
    CHECK_MESSAGE(formats >= 100u, "only " << formats << " formats decoded");
    CHECK_MESSAGE(failures == 0u, failures << " texels did not come back the same; the first in " << first);
}

// ------------------------------------------------------------------ on the GPU

namespace
{
bool Supports(FRG::Test::Kit& kit, VkFormat format, VkFormatFeatureFlags features)
{
    VkFormatProperties p{};
    vkGetPhysicalDeviceFormatProperties(kit.gpu.device.PhysicalHandle(), format, &p);
    return (p.optimalTilingFeatures & features) == features;
}
double SrgbToLinear(double e) { return e <= 0.04045 ? e / 12.92 : std::pow((e + 0.055) / 1.055, 2.4); }
double LinearToSrgb(double l) { return l <= 0.0031308 ? 12.92 * l : 1.055 * std::pow(l, 1.0 / 2.4) - 0.055; }
// How far apart two decoded components of a GPU's write may be: one step of the component for normalized ones (the
// specification lets the GPU take either of the two nearest), for SRGB one step of the code around the value, in
// light; a relative 2^-m for floats of m mantissa bits; nothing for integers.
double Step(const FormatComponent& c, double v)
{
    switch (c.numeric)
    {
    case NumericFormat::Unorm: return 1.0 / double((uint64_t(1) << c.bits) - 1u) * 1.0001;
    case NumericFormat::Srgb:
    {
        const double top = double((uint64_t(1) << c.bits) - 1u);
        if (c.name == 'A') return 1.0 / top * 1.0001;
        const double k = std::round(LinearToSrgb(std::clamp(v, 0.0, 1.0)) * top);
        const double up = SrgbToLinear(std::min(k + 1.0, top) / top) - SrgbToLinear(k / top);
        const double down = SrgbToLinear(k / top) - SrgbToLinear(std::max(k - 1.0, 0.0) / top);
        return std::max(up, down) * 1.0001;
    }
    case NumericFormat::Snorm: return 1.0 / double((uint64_t(1) << (c.bits - 1u)) - 1u) * 1.0001;
    case NumericFormat::Ufloat:
    case NumericFormat::Sfloat: return std::abs(v) * std::ldexp(1.0, -int(c.bits == 16u ? 10u : c.bits == 32u ? 23u : c.bits - 5u)) * 1.0001;
    default: return 0.0;
    }
}
size_t Slot(char n) { return n == 'G' ? 1u : n == 'B' ? 2u : n == 'A' ? 3u : 0u; }
bool IsInteger(const FormatInfo& f) { return f.components[0].numeric == NumericFormat::Uint || f.components[0].numeric == NumericFormat::Sint; }
// The colour formats the GPU tests use, one of each kind of component.
const VkFormat kColourFormats[] = {
    VK_FORMAT_R8_UNORM, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_R8_SNORM,
    VK_FORMAT_R16G16_SNORM, VK_FORMAT_R16_UNORM, VK_FORMAT_R16_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT, VK_FORMAT_R32_SFLOAT,
    VK_FORMAT_R32G32B32A32_SFLOAT, VK_FORMAT_A2B10G10R10_UNORM_PACK32, VK_FORMAT_B10G11R11_UFLOAT_PACK32,
    VK_FORMAT_R5G6B5_UNORM_PACK16, VK_FORMAT_R8_UINT, VK_FORMAT_R16_SINT, VK_FORMAT_R32_UINT, VK_FORMAT_R32G32_SINT};
} // namespace

FRG_TEST("What the GPU writes clearing an image is what EncodeTexel gives, to one step",
         "A test that reads back what the GPU drew needs the CPU's idea of the same bytes; the specification lets a GPU "
         "round a normalized number to either of the two nearest, so a correct check allows one step.",
         "A component further off than one step means DecodeTexel or EncodeTexel reads that kind of component wrongly: "
         "the message names the format and the component. A format the GPU cannot clear is skipped.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        uint32_t checked = 0u;
        for (VkFormat format : kColourFormats)
        {
            if (!Supports(*kit, format, VK_FORMAT_FEATURE_TRANSFER_DST_BIT | VK_FORMAT_FEATURE_TRANSFER_SRC_BIT)) continue;
            const FormatInfo& f = *FindFormat(format);
            auto image = ImageBuilder().SetExtent(1u, 1u).SetFormat(format).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                             .Build(kit->gpu.device, *kit->allocator);
            REQUIRE_MESSAGE(image, NameOf(format) << ": " << (image ? "" : image.GetError().Detail()));
            TexelValue want;
            VkClearColorValue clear{};
            if (IsInteger(f))
            {
                want.rgba = {200.0, 7.0, 0.0, 1.0};
                if (f.components[0].numeric == NumericFormat::Sint) want.rgba = {-200.0, 7.0, 0.0, 1.0};
                for (int i = 0; i < 4; ++i) { clear.int32[i] = int32_t(want.rgba[i]); }
            }
            else
            {
                want.rgba = {0.2, 0.4, 0.6, 0.8};
                if (f.components[0].numeric == NumericFormat::Snorm) want.rgba = {-0.6, 0.3, 0.0, 1.0};
                for (int i = 0; i < 4; ++i) clear.float32[i] = float(want.rgba[i]);
            }
            Buffer out = FRG::Test::MakeBuffer(*kit, f.blockBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
            ImageDesc shape;
            shape.extent = {1u, 1u};
            shape.format = format;
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
                vkCmdClearColorImage(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);
                RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            });
            std::vector<std::byte> bytes(f.blockBytes);
            std::memcpy(bytes.data(), out.MappedData(), f.blockBytes);
            const TexelValue got = Decode(format, bytes);
            auto encoded = EncodeTexel(format, want);
            REQUIRE(encoded);
            const TexelValue expected = Decode(format, *encoded);
            for (uint32_t i = 0; i < f.componentCount; ++i)
            {
                const size_t s = Slot(f.components[i].name);
                CHECK_MESSAGE(std::abs(got.rgba[s] - expected.rgba[s]) <= Step(f.components[i], expected.rgba[s]),
                              NameOf(format) << ", " << f.components[i].name << ": the GPU stored " << got.rgba[s] << ", EncodeTexel " << expected.rgba[s]);
            }
            ++checked;
        }
        CHECK_MESSAGE(checked >= 10u, "only " << checked << " formats could be cleared");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("What a shader reads from EncodeTexel's bytes is what DecodeTexel says",
         "The other direction: a texture's bytes written by the CPU, read by a shader as numbers. If the two disagree, "
         "every texture the engine uploads is off.",
         "texelFetch reads the texel with no filtering. A component further off than 1 part in 10^5 (a normalized or "
         "floating-point one), one step of the code (SRGB's R, G, B) or at all (an integer) means EncodeTexel wrote other bytes than the format means, or "
         "DecodeTexel reads them differently. A format the GPU cannot sample is skipped.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        auto sets = DescriptorAllocator::Create(kit->gpu.device);
        auto sampler = SamplerBuilder().SetFilter(Filter::Nearest).SetMipmapMode(MipmapMode::Nearest).Build(kit->gpu.device);
        REQUIRE((layout && sets && sampler));
        const FRG::Test::RawCompute floats(kit->gpu.device.Handle(), test49::k_fetchf_comp, layout->Handle());
        const FRG::Test::RawCompute uints(kit->gpu.device.Handle(), test49::k_fetchu_comp, layout->Handle());
        const FRG::Test::RawCompute ints(kit->gpu.device.Handle(), test49::k_fetchi_comp, layout->Handle());
        uint32_t checked = 0u;
        for (VkFormat format : kColourFormats)
        {
            if (!Supports(*kit, format, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT)) continue;
            const FormatInfo& f = *FindFormat(format);
            TexelValue value;
            value.rgba = IsInteger(f) ? std::array<double, 4>{f.components[0].numeric == NumericFormat::Sint ? -9.0 : 9.0, 3.0, 0.0, 1.0}
                                      : f.components[0].numeric == NumericFormat::Snorm ? std::array<double, 4>{-0.75, 0.25, 0.0, 1.0}
                                                                                         : std::array<double, 4>{0.125, 0.5, 0.875, 0.25};
            auto bytes = EncodeTexel(format, value);
            REQUIRE(bytes);
            const TexelValue want = Decode(format, *bytes);
            auto image = ImageBuilder().SetExtent(1u, 1u).SetFormat(format).AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                             .Build(kit->gpu.device, *kit->allocator);
            REQUIRE(image);
            Buffer staging = FRG::Test::MakeBuffer(*kit, f.blockBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            std::memcpy(staging.MappedData(), bytes->data(), f.blockBytes);
            ImageDesc shape;
            shape.extent = {1u, 1u};
            shape.format = format;
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(cb, staging.Handle(), image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            });
            auto set = sets->Allocate(*layout);
            REQUIRE(set);
            Buffer out = FRG::Test::MakeBuffer(*kit, 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
            DescriptorWriter()
                .WriteImage(0u, image->View(), sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
                .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
            const bool isUint = f.components[0].numeric == NumericFormat::Uint, isSint = f.components[0].numeric == NumericFormat::Sint;
            (isUint ? uints : isSint ? ints : floats).Dispatch(*kit, *set, 1u);
            double read[4];
            if (isUint) { uint32_t w[4]; std::memcpy(w, out.MappedData(), 16u); for (int i = 0; i < 4; ++i) read[i] = w[i]; }
            else if (isSint) { int32_t w[4]; std::memcpy(w, out.MappedData(), 16u); for (int i = 0; i < 4; ++i) read[i] = w[i]; }
            else { float w[4]; std::memcpy(w, out.MappedData(), 16u); for (int i = 0; i < 4; ++i) read[i] = w[i]; }
            for (uint32_t i = 0; i < 4u; ++i)
            {
                // A sampled value is "accurate to about 1 part in 10^5" (the specification's bound for floating-point
                // computation outside shaders, taken here for sampling; the specification gives none for a fetched
                // texel's conversion); an integer is exact. The sRGB curve has no such number: R, G and B of an SRGB
                // format may be one step of the code off, no more.
                double tolerance = (isUint || isSint) ? 0.0 : 1e-5 * std::max(1.0, std::abs(want.rgba[i]));
                for (uint32_t k = 0; k < f.componentCount; ++k)
                    if (Slot(f.components[k].name) == i && f.components[k].numeric == NumericFormat::Srgb && f.components[k].name != 'A')
                        tolerance = Step(f.components[k], want.rgba[i]);
                CHECK_MESSAGE(std::abs(read[i] - want.rgba[i]) <= tolerance,
                              NameOf(format) << ", component " << i << ": the shader read " << read[i] << ", DecodeTexel says " << want.rgba[i]);
            }
            ++checked;
        }
        CHECK_MESSAGE(checked >= 10u, "only " << checked << " formats could be sampled");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A depth image's bytes are what DecodeTexel says, for D16, X8_D24 and D32",
         "Reading a depth buffer back is how a test checks a depth test; each depth format has its own bytes, and D24's "
         "are four bytes with the top one unused.",
         "Depth cleared to 0.25 must read 0.25 to one step: a D16 or X8_D24 depth read as the wrong number of bits, or "
         "D32 as an integer, is far off. A format the GPU cannot use as a depth attachment is skipped.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        uint32_t checked = 0u;
        for (VkFormat format : {VK_FORMAT_D16_UNORM, VK_FORMAT_X8_D24_UNORM_PACK32, VK_FORMAT_D32_SFLOAT})
        {
            if (!Supports(*kit, format, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_TRANSFER_SRC_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT)) continue;
            const FormatInfo& f = *FindFormat(format);
            auto image = ImageBuilder().SetExtent(1u, 1u).SetFormat(format).AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                             .Build(kit->gpu.device, *kit->allocator);
            REQUIRE(image);
            Buffer out = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
            ImageDesc shape;
            shape.extent = {1u, 1u};
            shape.format = format;
            shape.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
            const VkBufferImageCopy copy = MakeBufferImageCopy(shape, 0u, 0u, 1u);
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                const VkClearDepthStencilValue clear{0.25f, 0u};
                const VkImageSubresourceRange all{VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 1u, 0u, 1u};
                vkCmdClearDepthStencilImage(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
                TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);
                RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            });
            std::vector<std::byte> bytes(f.blockBytes);
            std::memcpy(bytes.data(), out.MappedData(), f.blockBytes);
            const double depth = Decode(format, bytes).rgba[0];
            CHECK_MESSAGE(std::abs(depth - 0.25) <= Step(f.components[0], 0.25) + 1e-7, NameOf(format) << ": depth " << depth << ", not 0.25");
            ++checked;
        }
        CHECK_MESSAGE(checked >= 1u, "no depth format could be used");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
