/**
 * @file    Colour.hpp
 * @brief   Colours by name, and the conversions every app needs. Shipped ready-made: no lesson writes it.
 */
#pragma once

#include <glm/glm.hpp>

#include <cmath>
#include <cstdint>

#include <vulkan/vulkan_core.h>

namespace FRG::Common
{

/// A linear RGBA colour, each channel 0 to 1.
struct Colour final
{
    float r{0.f}, g{0.f}, b{0.f}, a{1.f};

    /// @brief  As a clear value for a colour attachment (VkClearValue.color.float32).
    [[nodiscard]] VkClearValue AsClearValue() const noexcept
    {
        VkClearValue v{};
        v.color.float32[0] = r; v.color.float32[1] = g; v.color.float32[2] = b; v.color.float32[3] = a;
        return v;
    }
    [[nodiscard]] VkClearColorValue AsClearColor() const noexcept { return AsClearValue().color; }
    [[nodiscard]] glm::vec4 AsVec4() const noexcept { return {r, g, b, a}; }
    [[nodiscard]] glm::vec3 AsVec3() const noexcept { return {r, g, b}; }

    /// @brief  From 0xRRGGBB, each byte read as 0 to 255 and divided by 255; alpha 1. No sRGB decoding: the bytes are
    ///         taken as they are.
    [[nodiscard]] static constexpr Colour FromHex(uint32_t rgb) noexcept
    {
        return {static_cast<float>((rgb >> 16) & 0xFFu) / 255.f, static_cast<float>((rgb >> 8) & 0xFFu) / 255.f,
                static_cast<float>(rgb & 0xFFu) / 255.f, 1.f};
    }
};

namespace Colours
{
inline constexpr Colour Black{0.f, 0.f, 0.f, 1.f};
inline constexpr Colour White{1.f, 1.f, 1.f, 1.f};
inline constexpr Colour Red{1.f, 0.f, 0.f, 1.f};
inline constexpr Colour Green{0.f, 1.f, 0.f, 1.f};
inline constexpr Colour Blue{0.f, 0.f, 1.f, 1.f};
inline constexpr Colour Yellow{1.f, 1.f, 0.f, 1.f};
inline constexpr Colour Cyan{0.f, 1.f, 1.f, 1.f};
inline constexpr Colour Magenta{1.f, 0.f, 1.f, 1.f};
inline constexpr Colour Grey{0.5f, 0.5f, 0.5f, 1.f};
inline constexpr Colour Plum{0.4f, 0.f, 0.2f, 1.f};          ///< a dark background to clear to
inline constexpr Colour Transparent{0.f, 0.f, 0.f, 0.f};
} // namespace Colours

/// @brief  The sRGB transfer function's inverse: a stored sRGB value (0 to 1) to linear light.
[[nodiscard]] inline float SrgbToLinear(float s) noexcept
{
    return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f);
}

/// @brief  Linear light (0 to 1) to the value sRGB stores.
[[nodiscard]] inline float LinearToSrgb(float l) noexcept
{
    return l <= 0.0031308f ? l * 12.92f : 1.055f * std::pow(l, 1.f / 2.4f) - 0.055f;
}

/// @brief  A channel 0 to 1 as the byte an 8-bit UNORM format stores: rounded to nearest, clamped.
[[nodiscard]] inline uint8_t ToUnorm8(float v) noexcept
{
    const float c = v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
    return static_cast<uint8_t>(std::lround(c * 255.f));
}

} // namespace FRG::Common
