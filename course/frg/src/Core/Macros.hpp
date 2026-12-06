/**
 * @file    Macros.hpp
 * @brief   The engine's macros: FRG_CHECK, FRG_TRY, FRG_TRY_VOID (Lesson 10), FRG_LOG_CATEGORY,
 *          FRG_LOG_CATEGORY_FILE, FRG_ASSERT (Lesson 05) and FRG_ENABLE_FLAGS (for Core/Flags.hpp's Flags;
 *          nothing uses it today). Given: you read them, you do not write them.
 * @details They live here, in src/, and not in include/, so that an app never sees them: apps are built with
 *          include/ only, and the course's rule is "no macros for users" (Lesson 10, Step 6). An app does the same
 *          work with functions: Core::Call for a Vulkan call, App::LogCategory() for its log category. Every module's
 *          Pch.hpp includes this header, so each .cpp of the engine has the macros; the tests get them through
 *          tests/TestSupport.hpp.
 */
#ifndef FRG_SRC_CORE_MACROS_HPP
#define FRG_SRC_CORE_MACROS_HPP

#include <string>
#include <string_view>
#include <utility>

#include <Core/Flags.hpp>
#include <Core/Log.hpp>
#include <Core/Result.hpp>

/// At the top of a class: its member functions' LogCategory() names the class.
#define FRG_LOG_CATEGORY(Name)                                                                    \
public:                                                                                           \
    [[nodiscard]] static constexpr ::FRG::Core::LogCategoryName LogCategory() noexcept { return {#Name}; } \
    [[nodiscard]] static constexpr ::FRG::Core::LogCategoryName LogCategory(std::string_view other) noexcept \
    { return {other}; }                                                                           \
private:

/// At the top of a .cpp file: LogCategory() outside any class in this file names @p Name.
#define FRG_LOG_CATEGORY_FILE(Name)                                                               \
    namespace {                                                                                   \
    [[nodiscard, maybe_unused]] constexpr ::FRG::Core::LogCategoryName LogCategory() noexcept { return {#Name}; } \
    [[nodiscard, maybe_unused]] constexpr ::FRG::Core::LogCategoryName LogCategory(std::string_view other) noexcept \
    { return {other}; }                                                                           \
    }

/// A bug, not a failure: if @p condition is false, log it as Critical and stop right here.
#define FRG_ASSERT(condition, message)                                                            \
    do {                                                                                          \
        if (!(condition)) ::FRG::Core::AssertionFailed(#condition, (message));                          \
    } while (false)

//----------------------------------------------------------------------------
// The macros. Each expands where it is written, so the errors and assertions they make record that
// place. Their temporaries are named frg...: FRG_CHECK's and FRG_TRY_VOID's end in an underscore,
// inside a block of their own; FRG_TRY's, in your scope, ends in its line number (frgTry_21), so
// two FRG_TRYs in one function never collide.
//----------------------------------------------------------------------------

#define FRG_CONCAT_INNER_(a, b) a##b
#define FRG_CONCAT_(a, b) FRG_CONCAT_INNER_(a, b)

/**
 * Calls a Vulkan function. A negative VkResult returns Error{VulkanCallFailed, the call, the result}
 * from the enclosing function; a positive one (VK_INCOMPLETE, VK_SUBOPTIMAL_KHR) is not a failure.
 * And if the validation layer reported an error during the call — counted on this thread by the
 * log — returns Error{ValidationFailed}, with the layer's message, even though the call succeeded. (A
 * messenger answering VK_TRUE makes the layer stop the call: VK_ERROR_VALIDATION_FAILED_EXT, VulkanCallFailed.)
 */
#define FRG_CHECK(call)                                                                           \
    do {                                                                                          \
        const uint64_t frgValidationBefore_ = ::FRG::Core::ValidationErrorsOnThisThread();              \
        const VkResult frgResult_ = (call);                                                       \
        if (frgResult_ < 0)                                                                       \
            return ::FRG::Core::Error(::FRG::Core::ErrorCode::VulkanCallFailed, #call, frgResult_);           \
        if (::FRG::Core::ValidationErrorsOnThisThread() != frgValidationBefore_)                        \
            return ::FRG::Core::Error(::FRG::Core::ErrorCode::ValidationFailed,                               \
                                std::string(#call) + ": " + ::FRG::Core::LastValidationErrorOnThisThread()); \
    } while (false)

/// Unwraps a Result: on success declares @p declaration with its value; on failure returns its
/// error from the enclosing function, with a frame naming @p expression and this place.
#define FRG_TRY(declaration, expression) FRG_TRY_IMPL_(FRG_CONCAT_(frgTry_, __LINE__), declaration, expression)
#define FRG_TRY_IMPL_(tmp, declaration, expression)                                               \
    auto tmp = (expression);                                                                      \
    if (!tmp) return std::move(tmp).GetError().Context(#expression);                              \
    declaration = std::move(tmp).Value()

/// The same for a Result<void>: nothing to declare. (FRG_ASSERT, for bugs rather than failures, is Lesson 05's, above.)
#define FRG_TRY_VOID(expression)                                                                  \
    do {                                                                                          \
        if (auto frgTry_ = (expression); !frgTry_)                                                \
            return std::move(frgTry_).GetError().Context(#expression);                            \
    } while (false)

/**
 * @brief Enables @c a|b on a scoped enum so it yields Flags<EnumT>. Nothing uses it today: a public header writes
 *        the operator out instead (Devices/PhysicalDevice.hpp, for SubgroupOp), since an app never sees this macro.
 * @note  Place at namespace scope after the enum. Without it, @c Bit::A|Bit::B
 *        will not compile, which is the point: opting in is deliberate.
 */
#define FRG_ENABLE_FLAGS(EnumT)                                                \
    [[nodiscard]] constexpr ::FRG::Core::Flags<EnumT> operator|(EnumT a, EnumT b) noexcept \
    {                                                                          \
        return ::FRG::Core::Flags<EnumT>{a} | ::FRG::Core::Flags<EnumT>{b};                \
    }

#endif // FRG_SRC_CORE_MACROS_HPP
