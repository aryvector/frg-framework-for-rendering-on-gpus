#include "Pch.hpp"   // the standard library, for this module (frg/src/Formats/Pch.hpp)
#include <Formats/Formats.hpp>

#include <Core/VkNames.hpp>

using namespace FRG::Core;

namespace FRG::Formats
{
//@@ step 9
float UnormToFloat(uint32_t value, uint32_t bits) noexcept
{
    // c / (2^b - 1), worked out in double: a 32-bit UNORM's top is not a float.
    return static_cast<float>(static_cast<double>(value) / static_cast<double>((uint64_t{1} << bits) - 1u));
}

uint32_t FloatToUnorm(float value, uint32_t bits) noexcept
{
    if (std::isnan(value))
        return 0u;
    const double f = std::clamp(static_cast<double>(value), 0.0, 1.0);
    return static_cast<uint32_t>(std::floor(f * static_cast<double>((uint64_t{1} << bits) - 1u) + 0.5));   // nearest, a half up
}

float SnormToFloat(int32_t value, uint32_t bits) noexcept
{
    // max(c / (2^(b-1) - 1), -1): the most negative number reads as -1 too.
    return static_cast<float>(std::max(static_cast<double>(value) / static_cast<double>((int64_t{1} << (bits - 1u)) - 1), -1.0));
}

int32_t FloatToSnorm(float value, uint32_t bits) noexcept
{
    if (std::isnan(value))
        return 0;
    const double r = std::clamp(static_cast<double>(value), -1.0, 1.0) * static_cast<double>((int64_t{1} << (bits - 1u)) - 1);
    return static_cast<int32_t>(r >= 0.0 ? std::floor(r + 0.5) : -std::floor(-r + 0.5));                 // nearest, a half away from 0
}
//@@ end

//@@ step 10
float SmallFloatToFloat(uint32_t bits, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept
{
    const uint32_t allOnes = (1u << exponentBits) - 1u;
    const int bias = static_cast<int>(1u << (exponentBits - 1u)) - 1;
    const bool negative = hasSign && ((bits >> (exponentBits + mantissaBits)) & 1u) != 0u;
    const uint32_t exponent = (bits >> mantissaBits) & allOnes;
    const uint32_t mantissa = bits & ((1u << mantissaBits) - 1u);
    const double scale = static_cast<double>(1u << mantissaBits);
    double v = 0.0;
    if (exponent == 0u)
        v = std::ldexp(mantissa / scale, 1 - bias);                          // a denormal: no hidden 1
    else if (exponent == allOnes)
        v = mantissa == 0u ? INFINITY : NAN;
    else
        v = std::ldexp(1.0 + mantissa / scale, static_cast<int>(exponent) - bias);
    return static_cast<float>(negative ? -v : v);
}

uint32_t FloatToSmallFloat(float value, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept
{
    const uint32_t allOnes = (1u << exponentBits) - 1u;
    const int bias = static_cast<int>(1u << (exponentBits - 1u)) - 1;
    const uint32_t sign = (hasSign && std::signbit(value)) ? 1u << (exponentBits + mantissaBits) : 0u;
    if (std::isnan(value))
        return sign | (allOnes << mantissaBits) | (1u << (mantissaBits - 1u));   // a quiet NaN
    if (!hasSign && std::signbit(value))
        return 0u;                                                              // no sign: negative is 0
    const double a = std::fabs(static_cast<double>(value));
    if (std::isinf(a))
        return sign | (allOnes << mantissaBits);
    if (a == 0.0)
        return sign;
    int e = 0;
    const double fraction = std::frexp(a, &e);                                  // a = fraction x 2^e, fraction in [0.5, 1)
    const int biased = e - 1 + bias;
    const double scale = static_cast<double>(1u << mantissaBits);
    uint64_t field = 0;
    if (biased >= 1)
        field = (static_cast<uint64_t>(biased) << mantissaBits) +
                static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale));   // a mantissa of 2^m carries
    else
        field = static_cast<uint64_t>(std::nearbyint(a / std::ldexp(1.0, 1 - bias) * scale));   // denormal, or the smallest normal
    if ((field >> mantissaBits) >= allOnes)
        return sign | (allOnes << mantissaBits);                                 // too large: infinity
    return sign | static_cast<uint32_t>(field);
}
//@@ end

//@@ step 11
namespace
{
uint64_t ReadLittle(std::span<const std::byte> bytes, size_t at, size_t count)
{
    uint64_t v = 0;
    for (size_t i = 0; i < count; ++i)
        v |= static_cast<uint64_t>(std::to_integer<uint8_t>(bytes[at + i])) << (8u * i);
    return v;
}

uint64_t Mask(uint32_t bits)
{
    return bits >= 64u ? ~uint64_t{0} : (uint64_t{1} << bits) - 1u;
}
} // namespace

std::array<uint64_t, 4> ExtractComponents(const FormatInfo& format, std::span<const std::byte> texel) noexcept
{
    std::array<uint64_t, 4> out{};
    if (format.compressed || texel.size() < format.blockBytes)
        return out;
    if (format.packedBits != 0u)
    {
        // One word: the last component in its lowest bits, each earlier one above it.
        const uint64_t word = ReadLittle(texel, 0u, format.packedBits / 8u);
        uint32_t shift = 0u;
        for (uint32_t i = format.componentCount; i-- > 0u;)
        {
            out[i] = (word >> shift) & Mask(format.components[i].bits);
            shift += format.components[i].bits;
        }
        return out;
    }
    size_t at = 0u;                                                              // its own bytes for each, in name order
    for (uint32_t i = 0; i < format.componentCount; ++i)
    {
        const size_t count = format.components[i].bits / 8u;
        out[i] = ReadLittle(texel, at, count);
        at += count;
    }
    return out;
}
//@@ end

//@@ step 12
namespace
{
int64_t SignExtend(uint64_t v, uint32_t bits)
{
    return bits >= 64u ? static_cast<int64_t>(v) : static_cast<int64_t>(v << (64u - bits)) >> (64u - bits);
}

// R, G, B, A to 0 to 3; depth and stencil to 0, one aspect at a time.
size_t Slot(char name)
{
    return name == 'G' ? 1u : name == 'B' ? 2u : name == 'A' ? 3u : 0u;
}

double DecodeSrgb(double e) { return e <= 0.04045 ? e / 12.92 : std::pow((e + 0.055) / 1.055, 2.4); }

// Why a format is not decoded here, or nothing when it is.
std::optional<Error> Unsupported(VkFormat format, const FormatInfo* f)
{
    if (f == nullptr)
        return Error(ErrorCode::NotSupported, "the format table has no " + std::string(NameOf(format)));
    const std::string name(f->name);
    if (f->compressed)
        return Error(ErrorCode::NotSupported, name + " is compressed: it is decoded a block at a time, not a texel (Lesson 51)");
    if (f->format == VK_FORMAT_E5B9G9R9_UFLOAT_PACK32)
        return Error(ErrorCode::NotSupported, name + " shares one exponent between its components, which this does not decode");
    if (f->format == VK_FORMAT_R16G16_S10_5_NV)                          // the table, from an older registry (Vulkan 1.3), calls it SINT
        return Error(ErrorCode::NotSupported, name + " is fixed point, its last 5 bits a fraction, which this does not decode");
    for (size_t i = 0; i + 2 < name.size(); ++i)            // R10X6, R12X4: padding bits beside a component (the YCbCr family)
        if ((name[i] == 'R' || name[i] == 'G' || name[i] == 'B' || name[i] == 'A') && std::isdigit(static_cast<unsigned char>(name[i + 1])))
        {
            size_t j = i + 1;
            while (j < name.size() && std::isdigit(static_cast<unsigned char>(name[j])))
                ++j;
            if (j < name.size() && name[j] == 'X')
                return Error(ErrorCode::NotSupported, name + " pads its components with unused bits, whose place the format table "
                                                             "does not hold (a YCbCr format), which this does not decode");
        }
    uint32_t depthBits = 0u;
    bool stencil = false;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        if (f->components[i].name == 'D') depthBits = f->components[i].bits;
        stencil = stencil || f->components[i].name == 'S';
        if (f->components[i].bits == 64u && f->components[i].numeric != NumericFormat::Sfloat)
            return Error(ErrorCode::NotSupported, name + " has 64-bit integers, and a double cannot hold every one exactly");
    }
    if (depthBits != 0u && stencil)   // the specification's "Depth/Stencil Aspect Copy" table
        return Error(ErrorCode::NotSupported, name + " holds depth and stencil: a copy moves one aspect at a time (depth as " +
                                                  (depthBits == 16u ? "VK_FORMAT_D16_UNORM" : depthBits == 24u ? "VK_FORMAT_X8_D24_UNORM_PACK32" : "VK_FORMAT_D32_SFLOAT") +
                                                  ", stencil as VK_FORMAT_S8_UINT)");
    return std::nullopt;
}
} // namespace

Result<TexelValue> DecodeTexel(VkFormat format, std::span<const std::byte> texel)
{
    const FormatInfo* f = FindFormat(format);
    if (std::optional<Error> why = Unsupported(format, f))
        return *why;
    if (texel.size() != f->blockBytes)
        return Error(ErrorCode::InvalidArgument, std::string(f->name) + " has " + std::to_string(f->blockBytes) + " bytes a texel, not " +
                                                     std::to_string(texel.size()));
    const std::array<uint64_t, 4> raw = ExtractComponents(*f, texel);
    TexelValue t;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        const FormatComponent& c = f->components[i];
        const uint64_t v = raw[i];
        double x = 0.0;
        switch (c.numeric)
        {
        case NumericFormat::Unorm: x = static_cast<double>(v) / static_cast<double>(Mask(c.bits)); break;
        case NumericFormat::Srgb:
            x = static_cast<double>(v) / static_cast<double>(Mask(c.bits));
            if (c.name != 'A')
                x = DecodeSrgb(x);                                               // light; alpha is not encoded
            break;
        case NumericFormat::Snorm:
            x = std::max(static_cast<double>(SignExtend(v, c.bits)) / static_cast<double>(Mask(c.bits - 1u)), -1.0);
            break;
        case NumericFormat::Uscaled:
        case NumericFormat::Uint: x = static_cast<double>(v); break;
        case NumericFormat::Sscaled:
        case NumericFormat::Sint: x = static_cast<double>(SignExtend(v, c.bits)); break;
        case NumericFormat::Ufloat: x = SmallFloatToFloat(static_cast<uint32_t>(v), 5u, c.bits - 5u, false); break;
        case NumericFormat::Sfloat:
            x = c.bits == 16u   ? static_cast<double>(SmallFloatToFloat(static_cast<uint32_t>(v), 5u, 10u, true))
              : c.bits == 32u   ? static_cast<double>(std::bit_cast<float>(static_cast<uint32_t>(v)))
                                : std::bit_cast<double>(v);
            break;
        }
        t.rgba[Slot(c.name)] = x;
    }
    return t;
}
//@@ end

//@@ step 13
namespace
{
double EncodeSrgb(double l) { return l <= 0.0031308 ? 12.92 * l : 1.055 * std::pow(l, 1.0 / 2.4) - 0.055; }

void WriteLittle(std::vector<std::byte>& bytes, size_t at, size_t count, uint64_t v)
{
    for (size_t i = 0; i < count; ++i)
        bytes[at + i] = std::byte(static_cast<uint8_t>(v >> (8u * i)));
}
} // namespace

Result<std::vector<std::byte>> EncodeTexel(VkFormat format, const TexelValue& value)
{
    const FormatInfo* f = FindFormat(format);
    if (std::optional<Error> why = Unsupported(format, f))
        return *why;
    std::array<uint64_t, 4> raw{};
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        const FormatComponent& c = f->components[i];
        const double x = value.rgba[Slot(c.name)];
        const double top = static_cast<double>(Mask(c.bits));
        uint64_t v = 0;
        switch (c.numeric)
        {
        case NumericFormat::Unorm: v = std::isnan(x) ? 0u : static_cast<uint64_t>(std::floor(std::clamp(x, 0.0, 1.0) * top + 0.5)); break;
        case NumericFormat::Srgb:
        {
            const double l = std::isnan(x) ? 0.0 : std::clamp(x, 0.0, 1.0);
            v = static_cast<uint64_t>(std::floor((c.name == 'A' ? l : EncodeSrgb(l)) * top + 0.5));
            break;
        }
        case NumericFormat::Snorm:
        {
            const double r = std::isnan(x) ? 0.0 : std::clamp(x, -1.0, 1.0) * static_cast<double>(Mask(c.bits - 1u));
            v = static_cast<uint64_t>(static_cast<int64_t>(r >= 0.0 ? std::floor(r + 0.5) : -std::floor(-r + 0.5)));
            break;
        }
        case NumericFormat::Uscaled:
        case NumericFormat::Uint: v = std::isnan(x) ? 0u : static_cast<uint64_t>(std::clamp(std::nearbyint(x), 0.0, top)); break;
        case NumericFormat::Sscaled:
        case NumericFormat::Sint:
        {
            const double low = -static_cast<double>(uint64_t{1} << (c.bits - 1u)), high = static_cast<double>(Mask(c.bits - 1u));
            v = static_cast<uint64_t>(static_cast<int64_t>(std::isnan(x) ? 0.0 : std::clamp(std::nearbyint(x), low, high)));
            break;
        }
        case NumericFormat::Ufloat: v = FloatToSmallFloat(static_cast<float>(x), 5u, c.bits - 5u, false); break;
        case NumericFormat::Sfloat:
            v = c.bits == 16u   ? FloatToSmallFloat(static_cast<float>(x), 5u, 10u, true)
              : c.bits == 32u   ? std::bit_cast<uint32_t>(static_cast<float>(x))
                                : std::bit_cast<uint64_t>(x);
            break;
        }
        raw[i] = v;
    }
    std::vector<std::byte> out(f->blockBytes, std::byte{0});
    if (f->packedBits != 0u)
    {
        uint64_t word = 0;
        uint32_t shift = 0u;
        for (uint32_t i = f->componentCount; i-- > 0u;)                        // the same order ExtractComponents reads
        {
            word |= (raw[i] & Mask(f->components[i].bits)) << shift;          // a negative number's upper bits off
            shift += f->components[i].bits;
        }
        WriteLittle(out, 0u, f->packedBits / 8u, word);
        return out;
    }
    size_t at = 0u;
    for (uint32_t i = 0; i < f->componentCount; ++i)
    {
        const size_t count = f->components[i].bits / 8u;
        WriteLittle(out, at, count, raw[i]);
        at += count;
    }
    return out;
}
//@@ end
} // namespace FRG::Formats
