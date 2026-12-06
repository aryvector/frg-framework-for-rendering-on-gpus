/**
 * @file    ApiVersion.hpp
 * @brief   Vulkan API version as a comparable value type.
 * @details Design discussion: lessons/engine/api-version.html
 */
#pragma once

#include <compare>
#include <cstdint>

namespace FRG::Devices
{

/**
 * @brief A Vulkan API version, compared by major and minor only.
 * @note  Trivially copyable, exactly four bytes. Pass by value.
 */
class ApiVersion final
{
public:
    constexpr ApiVersion() noexcept = default;

    /**
     * @brief   Constructs from explicit fields.
     * @param   major    0..127.   @param minor 0..1023.
     * @param   patch    0..4095. No comparison uses it.
     * @param   variant  Non-zero means this is not Vulkan.
     */
    constexpr ApiVersion(uint32_t major, uint32_t minor,
                         uint32_t patch = 0u, uint32_t variant = 0u) noexcept
        : packed_{(variant << 29) | (major << 22) | (minor << 12) | patch} {}

    /// @brief Wraps a packed word exactly as Vulkan reported it.
    [[nodiscard]] static constexpr ApiVersion FromPacked(uint32_t packed) noexcept;

    constexpr uint32_t Major()   const noexcept { return (packed_ >> 22) & 0x7Fu;  }
    constexpr uint32_t Minor()   const noexcept { return (packed_ >> 12) & 0x3FFu; }
    constexpr uint32_t Patch()   const noexcept { return  packed_        & 0xFFFu; }
    constexpr uint32_t Variant() const noexcept { return  packed_ >> 29;           }
    constexpr uint32_t Packed()  const noexcept { return  packed_;                 }

    /// @brief True when this denotes standard Vulkan, i.e. variant is zero.
    constexpr bool IsVulkan() const noexcept { return Variant() == 0u; }

    /**
     * @brief   Orders by major then minor. Patch takes no part, so the ordering is weak: 1.3.0 and
     *          1.3.275 are equivalent, yet still distinguishable by Patch().
     * @warning Meaningless across differing variants. Guard with @ref IsVulkan.
     * @par What must hold
     * Major decides, then Minor when the majors are equal. Patch and variant take no part, which a
     * comparison of @c packed_ would let them do.
     */
    [[nodiscard]] constexpr std::weak_ordering
        operator<=>(const ApiVersion& other) const noexcept;

    /// @note Declared separately: a defaulted <=> would compare packed_.
    constexpr bool operator==(const ApiVersion& other) const noexcept;

    /// @brief A copy with the patch field cleared.
    [[nodiscard("returns a modified copy; the original is unchanged")]]
    constexpr ApiVersion WithoutPatch() const noexcept;

private:
    uint32_t packed_{0u};
};

inline constexpr ApiVersion kApiFloor{1u, 3u};
inline constexpr ApiVersion kApiDesired{1u, 4u};

//----------------------------------------------------------------------------
// Implementation section.
//
// Everything below the line is constexpr or a template, so its body must be
// visible to every translation unit that uses it. That is a language rule, not
// a FRG convention: the compiler needs the body to evaluate a call at compile
// time, and it cannot reach into a .cpp to find it.
//
// Non-constexpr, non-template functions are different. Declare them here and
// define them in a .cpp of your own in src/Core/; the build scripts compile
// whatever they find in src/ and its module folders.
//----------------------------------------------------------------------------

// Written fresh during the reconstruction after Lesson 95: the original bodies
// were inserted by a step that left no recoverable trace. The tests below
// pin down exactly this behaviour.
constexpr ApiVersion ApiVersion::FromPacked(uint32_t packed) noexcept
{
    ApiVersion v;
    v.packed_ = packed;
    return v;
}

constexpr std::weak_ordering ApiVersion::operator<=>(const ApiVersion& other) const noexcept
{
    if (const auto c = Major() <=> other.Major(); c != 0) { return c; }
    return Minor() <=> other.Minor();
}

constexpr bool ApiVersion::operator==(const ApiVersion& other) const noexcept
{
    return Major() == other.Major() && Minor() == other.Minor();
}

constexpr ApiVersion ApiVersion::WithoutPatch() const noexcept
{
    return FromPacked(packed_ & ~0xFFFu);
}


} // namespace FRG::Devices