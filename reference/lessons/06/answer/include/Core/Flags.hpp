/**
 * @file    Flags.hpp
 * @brief   Type-safe bitmask over a scoped enum.
 * @details Vulkan's flag types are plain uint32_t, so nothing stops you passing
 *          buffer usage where image usage was wanted. This wrapper makes that a
 *          compile error while keeping the same machine representation.
 *          Design discussion: lessons/06-device-and-features.html#step-4
 */
#pragma once

#include <type_traits>

namespace FRG::Core
{

/**
 * @brief   A set of bits drawn from one scoped enum.
 * @tparam  EnumT  A scoped enum whose enumerators are distinct single bits.
 *
 * @note    Same size and layout as the underlying integer, so it can be handed
 *          straight to Vulkan once unwrapped.
 * @note    @c Bit::A|Bit::B compiles only for an enum that opts in, deliberately: write the operator for it, beside
 *          the enum, as Devices/PhysicalDevice.hpp does for SubgroupOp:
 *          @code
 *          [[nodiscard]] constexpr Core::Flags<SubgroupOp> operator|(SubgroupOp a, SubgroupOp b) noexcept
 *          {
 *              return Core::Flags<SubgroupOp>{a} | Core::Flags<SubgroupOp>{b};
 *          }
 *          @endcode
 */
template <typename EnumT>
class Flags final
{
    static_assert(std::is_enum_v<EnumT>, "Flags requires an enumeration type");

public:
    using MaskType = std::underlying_type_t<EnumT>;

    constexpr Flags() noexcept = default;

    /// @brief Constructs a mask holding exactly one bit.
    constexpr Flags(EnumT bit) noexcept : mask_{static_cast<MaskType>(bit)} {}

    /// @brief Constructs from a raw mask, e.g. one Vulkan handed back.
    [[nodiscard]] static constexpr Flags FromMask(MaskType mask) noexcept;

    /// @brief The raw value, for passing to Vulkan.
    [[nodiscard]] constexpr MaskType Mask() const noexcept { return mask_; }

    /// @brief True when every bit of @p other is present here.
    [[nodiscard]] constexpr bool Contains(Flags other) const noexcept;

    /// @brief True when at least one bit of @p other is present.
    [[nodiscard]] constexpr bool Intersects(Flags other) const noexcept;

    /// @brief True when no bits are set.
    [[nodiscard]] constexpr bool Empty() const noexcept;

    constexpr Flags& operator|=(Flags other) noexcept;
    constexpr Flags& operator&=(Flags other) noexcept;

    [[nodiscard]] constexpr bool operator==(const Flags&) const noexcept = default;

private:
    MaskType mask_{};
};

template <typename EnumT>
[[nodiscard]] constexpr Flags<EnumT> operator|(Flags<EnumT> a, Flags<EnumT> b) noexcept;

template <typename EnumT>
[[nodiscard]] constexpr Flags<EnumT> operator&(Flags<EnumT> a, Flags<EnumT> b) noexcept;

/// @name Mixed operands
/// Combining a mask with a single bit is the common case, so it must work
/// without the caller wrapping the bit by hand.
/// @{
template <typename EnumT>
[[nodiscard]] constexpr Flags<EnumT> operator|(Flags<EnumT> a, EnumT b) noexcept;
template <typename EnumT>
[[nodiscard]] constexpr Flags<EnumT> operator|(EnumT a, Flags<EnumT> b) noexcept;
template <typename EnumT>
[[nodiscard]] constexpr Flags<EnumT> operator&(Flags<EnumT> a, EnumT b) noexcept;
/// @}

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

// YOUR IMPLEMENTATION GOES HERE.

//@@ step 8
template <typename EnumT>
constexpr Flags<EnumT> Flags<EnumT>::FromMask(MaskType mask) noexcept
{
    Flags flags;
    flags.mask_ = mask;
    return flags;
}

template <typename EnumT>
constexpr bool Flags<EnumT>::Empty() const noexcept
{
    return mask_ == 0;
}

template <typename EnumT>
constexpr bool Flags<EnumT>::Contains(Flags other) const noexcept
{
    return (mask_ & other.mask_) == other.mask_;     // every bit of other is set here
}

template <typename EnumT>
constexpr bool Flags<EnumT>::Intersects(Flags other) const noexcept
{
    return (mask_ & other.mask_) != 0;               // at least one bit of other is set here
}
//@@ end

//@@ step 9
template <typename EnumT>
constexpr Flags<EnumT>& Flags<EnumT>::operator|=(Flags other) noexcept
{
    mask_ |= other.mask_;
    return *this;
}

template <typename EnumT>
constexpr Flags<EnumT>& Flags<EnumT>::operator&=(Flags other) noexcept
{
    mask_ &= other.mask_;
    return *this;
}

template <typename EnumT>
constexpr Flags<EnumT> operator|(Flags<EnumT> a, Flags<EnumT> b) noexcept
{
    return Flags<EnumT>::FromMask(a.Mask() | b.Mask());
}

template <typename EnumT>
constexpr Flags<EnumT> operator&(Flags<EnumT> a, Flags<EnumT> b) noexcept
{
    return Flags<EnumT>::FromMask(a.Mask() & b.Mask());
}

template <typename EnumT>
constexpr Flags<EnumT> operator|(Flags<EnumT> a, EnumT b) noexcept
{
    return a | Flags<EnumT>{b};
}

template <typename EnumT>
constexpr Flags<EnumT> operator|(EnumT a, Flags<EnumT> b) noexcept
{
    return Flags<EnumT>{a} | b;
}

template <typename EnumT>
constexpr Flags<EnumT> operator&(Flags<EnumT> a, EnumT b) noexcept
{
    return a & Flags<EnumT>{b};
}
//@@ end

} // namespace FRG::Core
