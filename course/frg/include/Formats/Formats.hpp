/**
 * @file    Formats.hpp
 * @brief   What a texel's bytes mean: normalized and small floating-point numbers converted both ways, a texel's
 *          components taken out of its bytes, and a whole texel decoded to numbers and encoded back.
 * @details Design discussion: lessons/49-formats-and-their-rules.html
 *
 *          FormatTable.hpp (given, generated from the Vulkan registry) says what each format is made of; this header
 *          says what those bits mean, by the rules of the specification's "Fixed-Point Data Conversions" and its
 *          sections on 16-bit and unsigned 11- and 10-bit floating-point numbers, which take their definitions from the
 *          Khronos Data Format Specification. The CPU side of a test needs them: to write a texture's bytes, and to read
 *          back what the GPU wrote, in any format.
 */
#pragma once

#include <Formats/FormatTable.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace FRG::Formats
{

/// @brief   A texel as numbers, in R, G, B, A order whatever the format's own order. A component the format does not
///          have reads as 0, alpha as 1, as a shader reads it. Depth is in [0] and stencil in [0] too (one aspect at a
///          time). For an integer format (UINT, SINT) the numbers are whole and exact.
struct TexelValue final
{
    std::array<double, 4> rgba{0.0, 0.0, 0.0, 1.0};
};

/// @brief   c / (2^b - 1): the specification's "Conversion From Normalized Fixed-Point to Floating-Point", unsigned.
[[nodiscard]] float UnormToFloat(uint32_t value, uint32_t bits) noexcept;

/// @brief   @p value clamped to [0, 1], times 2^b - 1, rounded to the nearest whole number (a half up): the conversion
///          the specification says implementations "should" make. It allows either of the two nearest, so a GPU may
///          differ from this by 1.
[[nodiscard]] uint32_t FloatToUnorm(float value, uint32_t bits) noexcept;

/// @brief   max(c / (2^(b-1) - 1), -1): the signed conversion. The most negative value, -2^(b-1), reads as -1 too.
[[nodiscard]] float SnormToFloat(int32_t value, uint32_t bits) noexcept;

/// @brief   @p value clamped to [-1, 1], times 2^(b-1) - 1, rounded to the nearest (a half away from 0). Never gives
///          -2^(b-1).
[[nodiscard]] int32_t FloatToSnorm(float value, uint32_t bits) noexcept;

/**
 * @brief   The value of a small floating-point number of @p exponentBits and @p mantissaBits, with a sign bit above
 *          them when @p hasSign: half floats are (5, 10, true), the 11- and 10-bit floats of B10G11R11 (5, 6, false)
 *          and (5, 5, false).
 * @details The exponent is biased by 2^(e-1) - 1. An exponent of 0 is a denormal (no hidden 1); all ones is infinity
 *          when the mantissa is 0, NaN otherwise (the Khronos Data Format Specification's small floats, which the
 *          Vulkan specification's "16-Bit Floating-Point Numbers" and 11- and 10-bit sections point to).
 */
[[nodiscard]] float SmallFloatToFloat(uint32_t bits, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept;

/**
 * @brief   @p value as a small floating-point number, rounded to the nearest, a tie to the even mantissa. Too large is
 *          infinity; too small is a denormal or 0; NaN stays NaN. Without a sign, a negative value is 0.
 */
[[nodiscard]] uint32_t FloatToSmallFloat(float value, uint32_t exponentBits, uint32_t mantissaBits, bool hasSign) noexcept;

/**
 * @brief   The raw bits of each component of one texel of @p format, in the order of the format's name.
 * @details A packed format's components share one word of FormatInfo::packedBits: the last component is in its lowest
 *          bits, the first in its highest (X8_D24's depth is the low 24 of 32). Otherwise each component has its own
 *          bytes, in name order, each little-endian, as every machine the course runs on stores numbers.
 *          @p texel must hold FormatInfo::blockBytes bytes; a compressed format has no components to take out.
 */
[[nodiscard]] std::array<uint64_t, 4> ExtractComponents(const FormatInfo& format, std::span<const std::byte> texel) noexcept;

/**
 * @brief   One texel of @p format as numbers.
 * @details UNORM, SNORM: the conversions above. USCALED, SSCALED: the integer as a number. UINT, SINT: the integer.
 *          UFLOAT, SFLOAT: the floating-point value (16, 32 and 64 bits; 10 and 11 without a sign). SRGB: R, G and B
 *          decoded from the sRGB curve into light, A as UNORM.
 *          NotSupported for what this does not cover: compressed formats (Lesson 51), the shared exponent of
 *          E5B9G9R9, R16G16_S10_5_NV (fixed point, its last 5 bits a fraction, which the table, from the 1.3.275
 *          registry, calls SINT), the YCbCr family's padded formats (R10X6_UNORM_PACK16 and the like: the table does not say where
 *          their unused bits sit), 64-bit integers (a double cannot hold them all), combined depth and stencil
 *          (D16_UNORM_S8_UINT, D24_UNORM_S8_UINT, D32_SFLOAT_S8_UINT: a copy moves one aspect at a time, the depth as
 *          D16_UNORM, X8_D24_UNORM_PACK32 or D32_SFLOAT and the stencil as S8_UINT), formats the table does not have. InvalidArgument when @p texel is not one block's bytes.
 */
[[nodiscard]] Core::Result<TexelValue> DecodeTexel(VkFormat format, std::span<const std::byte> texel);

/**
 * @brief   The bytes of one texel of @p format holding @p value: DecodeTexel backwards. Normalized values are clamped
 *          and rounded as FloatToUnorm and FloatToSnorm do; integers are rounded to the nearest whole number and clamped
 *          to the component's range (the framework's choice: a clear would cast them); a value for a 32-, 16-, 11- or
 *          10-bit float is first made a float, as a clear value is, then rounded to the nearest, a tie to even. The same formats are NotSupported. Bits a packed word has no component for are 0.
 */
[[nodiscard]] Core::Result<std::vector<std::byte>> EncodeTexel(VkFormat format, const TexelValue& value);

} // namespace FRG::Formats