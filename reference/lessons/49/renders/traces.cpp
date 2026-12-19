// Lesson 49's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 49 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer (answer/src/Formats/Formats.cpp), which is linked first, so the answer's definitions are
// what runs. The byhand_ traces check the By-hand answers and the further cases. Nothing here needs a GPU. Built with cl
// (MSVC 19.51) and TestEngine.bat's flags (no optimization), as the tests are, on Windows 11 x64.
#include <Core/Result.hpp>
#include <Formats/FormatTable.hpp>
#include <Formats/Formats.hpp>
#include "trace_support.hpp"

#include <array>
#include <bit>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Formats;

static std::string Fmt(const char* format, double v)
{
    char s[64];
    std::snprintf(s, sizeof s, format, v);
    return s;
}
static bool Is(const std::array<uint64_t, 4>& c, uint64_t a, uint64_t b, uint64_t d, uint64_t e)
{
    return c[0] == a && c[1] == b && c[2] == d && c[3] == e;
}
static bool Is(const TexelValue& t, double a, double b, double c, double d)
{
    return t.rgba[0] == a && t.rgba[1] == b && t.rgba[2] == c && t.rgba[3] == d;
}
static bool Bytes(const Result<std::vector<std::byte>>& b, std::vector<int> want)
{
    if (!b || b->size() != want.size()) return false;
    for (size_t i = 0; i < want.size(); ++i)
        if (std::to_integer<int>((*b)[i]) != want[i]) return false;
    return true;
}
static std::vector<std::byte> Le(uint32_t w, size_t n)
{
    std::vector<std::byte> v;
    for (size_t i = 0; i < n; ++i) v.push_back(std::byte(uint8_t(w >> (8u * i))));
    return v;
}
static bool Refused(const Result<TexelValue>& r, ErrorCode code, const std::string& detail)
{
    return !r && r.GetError().Code() == code && r.GetError().Detail() == detail;
}

// =====================================================================================================================
// Step 9: normalized numbers
TRACE(step9)
{
    float a = UnormToFloat(128u, 8u);              // a: 0.501960814, 128 / 255
    CHECK(a == float(128.0 / 255.0) && Fmt("%.9f", a) == "0.501960814");
    WRONG("unorm_over_2b", a == 0.5f);
    float b = UnormToFloat(65535u, 16u);           // b: 1, the largest of 16 bits
    CHECK(b == 1.0f);
    uint32_t c = FloatToUnorm(0.5f, 8u);           // c: 128: 0.5 x 255 is 127.5, a half rounded up
    CHECK(c == 128u);
    WRONG("unorm_truncated", c == 127u);
    uint32_t d = FloatToUnorm(2.0f, 8u);           // d: 255: 2.0 is clamped to 1 first
    CHECK(d == 255u);
    float e = SnormToFloat(-128, 8u);              // e: -1, as for -127
    CHECK(e == -1.0f && SnormToFloat(-127, 8u) == -1.0f);
    WRONG("snorm_no_max", e == float(-128.0 / 127.0) && Fmt("%g", e) == "-1.00787");
    int32_t f = FloatToSnorm(-1.0f, 8u);           // f: -127, never -128
    CHECK(f == -127);
    WRONG("snorm_times_2b", f == -128 && FloatToSnorm(1.0f, 8u) == 128);
    int32_t g = FloatToSnorm(-0.5f, 8u);           // g: -64: -63.5, a half away from 0
    CHECK(g == -64);
    uint32_t h = FloatToUnorm(std::nanf(""), 8u);  // h: 0: a NaN is written as 0
    CHECK(h == 0u && FloatToSnorm(std::nanf(""), 8u) == 0);
    WRONG("unorm_no_nan", h == 0u);
    WRONG("snorm_no_nan", FloatToSnorm(std::nanf(""), 8u) == INT_MIN);
}

// Step 9, the further cases and By hand
TRACE(byhand_step9)
{
    CHECK(UnormToFloat(3u, 2u) == 1.0f);
    CHECK(UnormToFloat(4294967295u, 32u) == 1.0f);
    CHECK(UnormToFloat(0u, 8u) == 0.0f);
    CHECK(FloatToUnorm(-0.25f, 8u) == 0u);
    CHECK(FloatToUnorm(1.0f, 10u) == 1023u);
    CHECK(FloatToUnorm(1.0f, 16u) == 65535u);
    CHECK(SnormToFloat(-32768, 16u) == -1.0f);
    CHECK(SnormToFloat(127, 8u) == 1.0f);
    CHECK(FloatToSnorm(-2.0f, 8u) == -127);
    CHECK(FloatToSnorm(0.5f, 8u) == 64);
    bool trips = true;
    for (uint32_t c = 0u; c < 256u; ++c) trips = trips && FloatToUnorm(UnormToFloat(c, 8u), 8u) == c;
    for (uint32_t c = 0u; c < 1024u; ++c) trips = trips && FloatToUnorm(UnormToFloat(c, 10u), 10u) == c;
    for (int c = -127; c <= 127; ++c) trips = trips && FloatToSnorm(SnormToFloat(c, 8u), 8u) == c;
    CHECK(trips);
    // By hand: dividing by 2^b: 255 of 8 bits reads 255 / 256
    WRONG("unorm_over_2b", UnormToFloat(255u, 8u) == 0.99609375f);
}

// =====================================================================================================================
// Step 10: small floats
TRACE(step10)
{
    float one = SmallFloatToFloat(0x3C00u, 5u, 10u, true);       // one: 1: exponent 15, the bias, and mantissa 0
    CHECK(one == 1.0f);
    WRONG("small_bias_16", one == 0.5f);
    float tiny = SmallFloatToFloat(0x0001u, 5u, 10u, true);      // tiny: 2^-24, about 5.96e-08: a denormal
    CHECK(tiny == std::ldexp(1.0f, -24) && Fmt("%.2e", tiny) == "5.96e-08");
    WRONG("small_denormal_as_normal", tiny == std::ldexp(1.0f + std::ldexp(1.0f, -10), -14) && Fmt("%.2e", tiny) == "6.11e-05");
    uint32_t tenth = FloatToSmallFloat(0.1f, 5u, 10u, true);     // tenth: 0x2E66, which reads back as 0.09997559
    CHECK(tenth == 0x2E66u && Fmt("%.8f", SmallFloatToFloat(tenth, 5u, 10u, true)) == "0.09997559");
    uint32_t top = FloatToSmallFloat(65519.0f, 5u, 10u, true);   // top: 0x7BFF, 65504, the largest finite half float
    CHECK(top == 0x7BFFu && SmallFloatToFloat(top, 5u, 10u, true) == 65504.0f);
    uint32_t over = FloatToSmallFloat(65520.0f, 5u, 10u, true);  // over: 0x7C00, infinity: a tie, gone to the even 65536
    CHECK(over == 0x7C00u && std::isinf(SmallFloatToFloat(over, 5u, 10u, true)));
    WRONG("small_no_carry", over == 0x7BFFu);
    uint32_t below = FloatToSmallFloat(-1.0f, 5u, 6u, false);    // below: 0: an 11-bit float has no sign
    CHECK(below == 0u);
}

// Step 10, the further cases and By hand
TRACE(byhand_step10)
{
    // reading
    CHECK(SmallFloatToFloat(0xC000u, 5u, 10u, true) == -2.0f);
    CHECK(SmallFloatToFloat(0x7BFFu, 5u, 10u, true) == 65504.0f);
    CHECK(SmallFloatToFloat(0x0400u, 5u, 10u, true) == std::ldexp(1.0f, -14));
    CHECK(std::isinf(SmallFloatToFloat(0x7C00u, 5u, 10u, true)) && SmallFloatToFloat(0x7C00u, 5u, 10u, true) > 0.0f);
    CHECK(std::isnan(SmallFloatToFloat(0x7E00u, 5u, 10u, true)));
    CHECK(SmallFloatToFloat(0x8000u, 5u, 10u, true) == 0.0f && std::signbit(SmallFloatToFloat(0x8000u, 5u, 10u, true)));
    CHECK(SmallFloatToFloat(0x3C0u, 5u, 6u, false) == 1.0f && SmallFloatToFloat(0x7BFu, 5u, 6u, false) == 65024.0f);
    CHECK(SmallFloatToFloat(0x1E0u, 5u, 5u, false) == 1.0f && SmallFloatToFloat(0x3DFu, 5u, 5u, false) == 64512.0f);
    // writing
    CHECK(FloatToSmallFloat(std::ldexp(1.0f, -25), 5u, 10u, true) == 0x0000u);
    CHECK(FloatToSmallFloat(std::ldexp(3.0f, -25), 5u, 10u, true) == 0x0002u);
    CHECK(FloatToSmallFloat(std::ldexp(1.0f, -14) - std::ldexp(1.0f, -25), 5u, 10u, true) == 0x0400u);
    CHECK(FloatToSmallFloat(1.0f + std::ldexp(1.0f, -11), 5u, 10u, true) == 0x3C00u);
    const uint32_t threeSteps = FloatToSmallFloat(1.0f + std::ldexp(3.0f, -11), 5u, 10u, true);
    CHECK(threeSteps == 0x3C02u);
    CHECK(FloatToSmallFloat(INFINITY, 5u, 10u, true) == 0x7C00u && FloatToSmallFloat(-INFINITY, 5u, 10u, true) == 0xFC00u);
    CHECK(std::isnan(SmallFloatToFloat(FloatToSmallFloat(std::nanf(""), 5u, 10u, true), 5u, 10u, true)));
    const uint32_t minusZero = FloatToSmallFloat(-0.0f, 5u, 10u, true);
    CHECK(minusZero == 0x8000u);
    CHECK(FloatToSmallFloat(1e9f, 5u, 5u, false) == 0x3E0u);
    CHECK(FloatToSmallFloat(-2.0f, 5u, 10u, true) == 0xC000u);
    uint32_t wrong = 0u;
    for (uint32_t h = 0u; h < 65536u; ++h)
        if (((h >> 10) & 31u) != 31u || (h & 1023u) == 0u)
            wrong += FloatToSmallFloat(SmallFloatToFloat(h, 5u, 10u, true), 5u, 10u, true) != h;
    for (uint32_t h = 0u; h < 2048u; ++h)
        if (((h >> 6) & 31u) != 31u || (h & 63u) == 0u)
            wrong += FloatToSmallFloat(SmallFloatToFloat(h, 5u, 6u, false), 5u, 6u, false) != h;
    CHECK(wrong == 0u);
    // the nudge: frexp gives 65520 as 0.999755859375 x 2^16; its mantissa is 1023.5 steps of 2^-10
    int p = 0;
    CHECK(std::frexp(65520.0, &p) == 0.999755859375 && p == 16 && (0.999755859375 * 2.0 - 1.0) * 1024.0 == 1023.5);
    // the carry: 65520 is 1 + 2047/2048 times 2^15
    CHECK(65520.0 == (1.0 + 2047.0 / 2048.0) * 32768.0);
    // Step 4: 5 is 101 in binary, 1.01 x 2^2; 0x3C00 is sign 0, field 15 (01111), mantissa 0; 0x0001 is 2^-10 x 2^-14
    CHECK(0b101 == 5 && std::ldexp(1.25, 2) == 5.0 && 1.25 == 1.0 + 0.0 / 2.0 + 1.0 / 4.0);
    CHECK((0x3C00u >> 15) == 0u && ((0x3C00u >> 10) & 31u) == 0b01111u && (0x3C00u & 1023u) == 0u);
    CHECK(SmallFloatToFloat(0x0001u, 5u, 10u, true) == std::ldexp(1.0f, -10) * std::ldexp(1.0f, -14));
    CHECK(SmallFloatToFloat(0x7BFFu, 5u, 10u, true) == 65504.0f && std::ldexp(1.0, 16) == 65536.0);
    // By hand: the mantissa rounded down: 1 + 3 x 2^-11 is 0x3C01
    WRONG("small_truncated", threeSteps == 0x3C01u);
    // By hand: the sign taken with value < 0: -0 loses it
    WRONG("small_sign_by_less", minusZero == 0x0000u);
}

// =====================================================================================================================
// Step 11: the components of a texel
TRACE(step11)
{
    const std::byte bgra[4] = {std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}};
    std::array<uint64_t, 4> c = ExtractComponents(*FindFormat(VK_FORMAT_B8G8R8A8_UNORM), bgra);
        // c: 1, 2, 3, 4: B, G, R, A, in the name's order
    CHECK(Is(c, 1u, 2u, 3u, 4u));
    const std::byte word[4] = {std::byte{0x56}, std::byte{0x34}, std::byte{0x12}, std::byte{0xFF}};   // 0xFF123456, low byte first
    std::array<uint64_t, 4> d = ExtractComponents(*FindFormat(VK_FORMAT_X8_D24_UNORM_PACK32), word);
        // d: 0x123456, 0, 0, 0: the depth is the low 24 bits; the X byte, 0xFF, is not read
    CHECK(Is(d, 0x123456u, 0u, 0u, 0u));
}

// Step 11, the further cases and By hand
TRACE(byhand_step11)
{
    CHECK(Is(ExtractComponents(*FindFormat(VK_FORMAT_R8G8B8A8_UNORM), Le(0x04030201u, 4)), 1u, 2u, 3u, 4u));
    CHECK(((3u << 30) | (1u << 20) | (2u << 10) | 1000u) == 0xC0100BE8u);
    const auto a2 = ExtractComponents(*FindFormat(VK_FORMAT_A2B10G10R10_UNORM_PACK32), Le(0xC0100BE8u, 4));
    CHECK(Is(a2, 3u, 1u, 2u, 1000u));
    CHECK(((31u << 11) | (5u << 5) | 7u) == 0xF8A7u);
    CHECK(Is(ExtractComponents(*FindFormat(VK_FORMAT_R5G6B5_UNORM_PACK16), Le(0xF8A7u, 2)), 31u, 5u, 7u, 0u));
    const auto r16g16 = ExtractComponents(*FindFormat(VK_FORMAT_R16G16_UINT), Le(0x56781234u, 4));
    CHECK(Is(r16g16, 0x1234u, 0x5678u, 0u, 0u));
    CHECK(Is(ExtractComponents(*FindFormat(VK_FORMAT_R32_UINT), Le(0xFFFFFFFFu, 4)), 0xFFFFFFFFu, 0u, 0u, 0u));
    CHECK(Is(ExtractComponents(*FindFormat(VK_FORMAT_BC1_RGB_UNORM_BLOCK), std::vector<std::byte>(8u, std::byte{0xFF})), 0u, 0u, 0u, 0u));
    CHECK(Is(ExtractComponents(*FindFormat(VK_FORMAT_B8G8R8A8_UNORM), Le(0x030201u, 3)), 0u, 0u, 0u, 0u));
    // By hand: a packed word read from its first component, in the low bits, up: A 0, B 762, G 256, R 768
    WRONG("packed_first_low", Is(a2, 0u, 762u, 256u, 768u));
    // By hand: bytes read big-endian: 0x3412 and 0x7856
    WRONG("read_big_endian", Is(r16g16, 0x3412u, 0x7856u, 0u, 0u));
    // By hand: the offset not moved on: 0x1234 twice
    WRONG("offset_not_moved", Is(r16g16, 0x1234u, 0x1234u, 0u, 0u));
}

// =====================================================================================================================
// Step 12: a texel, decoded
TRACE(step12)
{
    const std::byte blue[4] = {std::byte{255}, std::byte{0}, std::byte{0}, std::byte{255}};
    Result<TexelValue> t = DecodeTexel(VK_FORMAT_B8G8R8A8_UNORM, blue);   // t->rgba: 0, 0, 1, 1: the first byte is blue
    CHECK(t && Is(*t, 0.0, 0.0, 1.0, 1.0));
    WRONG("slot_by_position", t && Is(*t, 1.0, 0.0, 0.0, 1.0));
    const std::byte grey[1] = {std::byte{51}};
    Result<TexelValue> r = DecodeTexel(VK_FORMAT_R8_UNORM, grey);         // r->rgba: 0.2, 0, 0, 1: no G or B, alpha 1
    CHECK(r && Is(*r, 0.2, 0.0, 0.0, 1.0));
    WRONG("all_four_entries", r && std::isnan(r->rgba[0]) && r->rgba[1] == 0.0 && r->rgba[2] == 0.0 && r->rgba[3] == 1.0);
    WRONG("unorm_through_float", r && r->rgba[0] == double(0.2f) && r->rgba[0] != 0.2);
    const std::byte half[2] = {std::byte{0x00}, std::byte{0x3C}};
    Result<TexelValue> h = DecodeTexel(VK_FORMAT_R16_SFLOAT, half);       // h->rgba: 1, 0, 0, 1: the bits 0x3C00
    CHECK(h && Is(*h, 1.0, 0.0, 0.0, 1.0));
    Result<TexelValue> s = DecodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, blue);
        // s: NotSupported, "VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: a copy moves one aspect at a time
        // (depth as VK_FORMAT_X8_D24_UNORM_PACK32, stencil as VK_FORMAT_S8_UINT)"
    CHECK(Refused(s, ErrorCode::NotSupported, "VK_FORMAT_D24_UNORM_S8_UINT holds depth and stencil: a copy moves one aspect at a "
                                              "time (depth as VK_FORMAT_X8_D24_UNORM_PACK32, stencil as VK_FORMAT_S8_UINT)"));
}

// Step 12, the further cases and By hand
TRACE(byhand_step12)
{
    const auto srgb = DecodeTexel(VK_FORMAT_R8G8B8A8_SRGB, Le(0x80BCBCBCu, 4));
    CHECK(srgb && std::abs(srgb->rgba[0] - 0.5029) < 0.0005 && srgb->rgba[0] == srgb->rgba[1] && srgb->rgba[1] == srgb->rgba[2]);
    CHECK(srgb && srgb->rgba[3] == 128.0 / 255.0 && Fmt("%.4f", srgb->rgba[0]) == "0.5029");
    CHECK(DecodeTexel(VK_FORMAT_R8_SNORM, Le(0x81u, 1))->rgba[0] == -1.0);
    CHECK(DecodeTexel(VK_FORMAT_R8_SNORM, Le(0x80u, 1))->rgba[0] == -1.0);
    CHECK(DecodeTexel(VK_FORMAT_R8_SNORM, Le(0x7Fu, 1))->rgba[0] == 1.0);
    const auto sint = DecodeTexel(VK_FORMAT_R16_SINT, Le(0xFFFFu, 2));
    CHECK(sint && sint->rgba[0] == -1.0);
    CHECK(DecodeTexel(VK_FORMAT_R8_SSCALED, Le(0xFEu, 1))->rgba[0] == -2.0);
    // Scaled numbers: R8_USCALED's 200 reads 200.0, R8_UNORM's 200 / 255
    CHECK(DecodeTexel(VK_FORMAT_R8_USCALED, Le(200u, 1))->rgba[0] == 200.0);
    CHECK(DecodeTexel(VK_FORMAT_R8_UNORM, Le(200u, 1))->rgba[0] == 200.0 / 255.0);
    CHECK(DecodeTexel(VK_FORMAT_R32_UINT, Le(0xFFFFFFFFu, 4))->rgba[0] == 4294967295.0);
    CHECK(DecodeTexel(VK_FORMAT_R32_SFLOAT, Le(std::bit_cast<uint32_t>(0.1f), 4))->rgba[0] == double(0.1f));
    CHECK(Fmt("%.15f", double(0.1f)) == "0.100000001490116");
    CHECK(Fmt("%.17g", double(0.2f)) == "0.20000000298023224");
    const auto d16s8 = DecodeTexel(VK_FORMAT_D16_UNORM_S8_UINT, Le(0u, 4));
    CHECK(!d16s8 && d16s8.GetError().Detail().find("(depth as VK_FORMAT_D16_UNORM, stencil as VK_FORMAT_S8_UINT)") != std::string::npos);
    CHECK(((0x1E0u << 22) | (0x3C0u << 11) | 0x3C0u) == 0x781E03C0u);
    CHECK(Is(*DecodeTexel(VK_FORMAT_B10G11R11_UFLOAT_PACK32, Le(0x781E03C0u, 4)), 1.0, 1.0, 1.0, 1.0));
    CHECK(DecodeTexel(VK_FORMAT_D16_UNORM, Le(0xFFFFu, 2))->rgba[0] == 1.0);
    const auto x8 = DecodeTexel(VK_FORMAT_X8_D24_UNORM_PACK32, Le(0xFF000000u, 4));
    CHECK(x8 && x8->rgba[0] == 0.0);
    CHECK(DecodeTexel(VK_FORMAT_S8_UINT, Le(200u, 1))->rgba[0] == 200.0);
    CHECK(Is(*DecodeTexel(VK_FORMAT_R64_SFLOAT, std::vector<std::byte>(8u, std::byte{0})), 0.0, 0.0, 0.0, 1.0));
    // the refusals
    const std::vector<std::byte> eight(8u, std::byte{0}), four(4u, std::byte{0}), two(2u, std::byte{0});
    CHECK(Refused(DecodeTexel(VK_FORMAT_BC1_RGB_UNORM_BLOCK, eight), ErrorCode::NotSupported,
                  "VK_FORMAT_BC1_RGB_UNORM_BLOCK is compressed: it is decoded a block at a time, not a texel (Lesson 51)"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_E5B9G9R9_UFLOAT_PACK32, four), ErrorCode::NotSupported,
                  "VK_FORMAT_E5B9G9R9_UFLOAT_PACK32 shares one exponent between its components, which this does not decode"));
    const std::byte fixedOne[4] = {std::byte{0x20}, std::byte{0}, std::byte{0x20}, std::byte{0}};
    const auto fixed = DecodeTexel(VK_FORMAT_R16G16_S10_5_NV, fixedOne);
    CHECK(Refused(fixed, ErrorCode::NotSupported,
                  "VK_FORMAT_R16G16_S10_5_NV is fixed point, its last 5 bits a fraction, which this does not decode"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_R10X6_UNORM_PACK16, two), ErrorCode::NotSupported,
                  "VK_FORMAT_R10X6_UNORM_PACK16 pads its components with unused bits, whose place the format table does not "
                  "hold (a YCbCr format), which this does not decode"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_R64_UINT, eight), ErrorCode::NotSupported,
                  "VK_FORMAT_R64_UINT has 64-bit integers, and a double cannot hold every one exactly"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_D32_SFLOAT_S8_UINT, eight), ErrorCode::NotSupported,
                  "VK_FORMAT_D32_SFLOAT_S8_UINT holds depth and stencil: a copy moves one aspect at a time (depth as "
                  "VK_FORMAT_D32_SFLOAT, stencil as VK_FORMAT_S8_UINT)"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_UNDEFINED, four), ErrorCode::NotSupported, "the format table has no VK_FORMAT_UNDEFINED"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_G8_B8R8_2PLANE_420_UNORM, four), ErrorCode::NotSupported,
                  "the format table has no VK_FORMAT_G8_B8R8_2PLANE_420_UNORM"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_R8G8B8A8_UNORM, Le(0x030201u, 3)), ErrorCode::InvalidArgument,
                  "VK_FORMAT_R8G8B8A8_UNORM has 4 bytes a texel, not 3"));
    CHECK(Refused(DecodeTexel(VK_FORMAT_R8G8B8A8_UNORM, std::vector<std::byte>(5u, std::byte{1})), ErrorCode::InvalidArgument,
                  "VK_FORMAT_R8G8B8A8_UNORM has 4 bytes a texel, not 5"));
    // By hand: SINT not sign-extended: 0xFFFF of R16_SINT reads 65535
    WRONG("sint_not_extended", sint && sint->rgba[0] == 65535.0);
    // By hand: R16G16_S10_5_NV let through: the table's SINT reads 1.0 in fixed point as 32
    WRONG("fixed_point_let_through", fixed && Is(*fixed, 32.0, 32.0, 0.0, 1.0));
    // By hand: any X in the name taken for padding: X8_D24_UNORM_PACK32 refused, though its depth decodes
    WRONG("any_x_is_padding", !x8 && x8.GetError().Code() == ErrorCode::NotSupported);
}

// =====================================================================================================================
// Step 13: a texel, encoded
TRACE(step13)
{
    TexelValue red;                                   // red.rgba: 0, 0, 0, 1
    CHECK(Is(red, 0.0, 0.0, 0.0, 1.0));
    red.rgba = {1.0, 0.1, 0.05, 1.0};                 // the red of a warning light
    Result<std::vector<std::byte>> b = EncodeTexel(VK_FORMAT_B8G8R8A8_UNORM, red);   // *b: 13 26 255 255: blue first
    CHECK(Bytes(b, {13, 26, 255, 255}));
    WRONG("encode_by_position", Bytes(b, {255, 26, 13, 255}));
    TexelValue big;
    big.rgba[0] = 300.0;                              // big.rgba: 300, 0, 0, 1
    Result<std::vector<std::byte>> u = EncodeTexel(VK_FORMAT_R8_UINT, big);   // *u: 255: clamped, not wrapped round to 44
    CHECK(Bytes(u, {255}) && 300 % 256 == 44);
    WRONG("uint_no_clamp", Bytes(u, {44}));
    Result<std::vector<std::byte>> s = EncodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, big);   // s: the error DecodeTexel gives
    CHECK(!s && !DecodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, Le(0u, 4)) &&
          s.GetError().Code() == DecodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, Le(0u, 4)).GetError().Code() &&
          s.GetError().Detail() == DecodeTexel(VK_FORMAT_D24_UNORM_S8_UINT, Le(0u, 4)).GetError().Detail());
}

// Step 13, the further cases and By hand
TRACE(byhand_step13)
{
    TexelValue v;
    v.rgba[0] = -300.0;
    CHECK(Bytes(EncodeTexel(VK_FORMAT_R8_SINT, v), {0x80}));
    v.rgba[0] = -5.0;
    CHECK(Bytes(EncodeTexel(VK_FORMAT_R8_UINT, v), {0}));
    v.rgba[0] = 0.5;
    CHECK(Bytes(EncodeTexel(VK_FORMAT_R8_UNORM, v), {128}));
    v.rgba[0] = 1.0;
    CHECK(Bytes(EncodeTexel(VK_FORMAT_X8_D24_UNORM_PACK32, v), {0xFF, 0xFF, 0xFF, 0x00}));
    v.rgba[0] = -1.0;
    CHECK(Bytes(EncodeTexel(VK_FORMAT_R8_SNORM, v), {0x81}));
    TexelValue neg;
    neg.rgba = {-1.0, 0.0, 0.0, 1.0};
    const auto packed = EncodeTexel(VK_FORMAT_A2B10G10R10_SNORM_PACK32, neg);
    CHECK(Bytes(packed, {0x01, 0x02, 0x00, 0x40}));     // the word 0x40000201: A 1 at bit 30, R -511 as 10 bits, 0x201
    // SRGB: R, G and B 0.5 through the curve, 188; alpha 0.5 as UNORM, 127.5 a half up, 128
    TexelValue halfLight;
    halfLight.rgba = {0.5, 0.5, 0.5, 0.5};
    CHECK(Bytes(EncodeTexel(VK_FORMAT_R8G8B8A8_SRGB, halfLight), {188, 188, 188, 128}));
    // the refusals: the error DecodeTexel gives, code and detail
    for (VkFormat f : {VK_FORMAT_BC1_RGB_UNORM_BLOCK, VK_FORMAT_E5B9G9R9_UFLOAT_PACK32, VK_FORMAT_R10X6_UNORM_PACK16, VK_FORMAT_R64_UINT,
                       VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_R16G16_S10_5_NV, VK_FORMAT_UNDEFINED,
                       VK_FORMAT_G8_B8R8_2PLANE_420_UNORM})
    {
        const FormatInfo* info = FindFormat(f);
        const auto e = EncodeTexel(f, TexelValue{});
        const auto d = DecodeTexel(f, std::vector<std::byte>(info ? info->blockBytes : 4u, std::byte{0}));
        CHECK(!e && !d && e.GetError().Code() == ErrorCode::NotSupported && e.GetError().Code() == d.GetError().Code() &&
              e.GetError().Detail() == d.GetError().Detail());
    }
    // every covered format: random texels decoded and encoded again come back as their own bytes (as the round trip test)
    uint32_t formats = 0u, failures = 0u;
    uint32_t seed = 49u;
    for (const FormatInfo& f : AllFormats())
    {
        if (!DecodeTexel(f.format, std::vector<std::byte>(f.blockBytes, std::byte{0}))) continue;
        ++formats;
        for (int k = 0; k < 64; ++k)
        {
            std::vector<std::byte> bytes(f.blockBytes);
            for (std::byte& b : bytes) { seed = seed * 1664525u + 1013904223u; b = std::byte(uint8_t(seed >> 24)); }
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
            if (f.packedBits != 0u && used < f.packedBits)
            {
                uint64_t word = 0;
                for (size_t i = 0; i < bytes.size(); ++i) word |= uint64_t(std::to_integer<uint8_t>(bytes[i])) << (8u * i);
                word &= (uint64_t(1) << used) - 1u;
                for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = std::byte(uint8_t(word >> (8u * i)));
            }
            auto value = DecodeTexel(f.format, bytes);
            auto again = value ? EncodeTexel(f.format, *value) : Result<std::vector<std::byte>>(value.GetError());
            failures += !again || *again != bytes;
        }
    }
    CHECK(formats == 122u && failures == 0u);
    // the texels left out: SNORM's most negative number and a NaN come back as other bytes for the same value
    CHECK(Bytes(EncodeTexel(VK_FORMAT_R8_SNORM, *DecodeTexel(VK_FORMAT_R8_SNORM, Le(0x80u, 1))), {0x81}));
    const auto nanBack = EncodeTexel(VK_FORMAT_R16_SFLOAT, *DecodeTexel(VK_FORMAT_R16_SFLOAT, Le(0x7C01u, 2)));
    CHECK(nanBack && !Bytes(nanBack, {0x01, 0x7C}) && std::isnan(DecodeTexel(VK_FORMAT_R16_SFLOAT, *nanBack)->rgba[0]));
    // By hand: no mask before the shift: -511's ones above bit 9 cover G, B and A: 01 FE FF FF
    WRONG("packed_no_mask", Bytes(packed, {0x01, 0xFE, 0xFF, 0xFF}));
}
