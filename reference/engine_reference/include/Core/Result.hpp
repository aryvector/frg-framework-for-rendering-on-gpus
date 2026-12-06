/**
 * @file    Result.hpp
 * @brief   A value or an error, never both. FRG's only failure channel.
 * @details Design discussion: lessons/10-error-handling.html
 *
 * @par Using a Result (an app's code: apps write no macros)
 * C++ has no one-line "return if it failed" without a macro, so each call that can fail takes a line or two:
 * @code
 *   // A step with no value: pass its error on.
 *   if (Result<void> step = commands.Begin(); !step) return step;
 *
 *   // A value: pass the error on, then use it.
 *   Result<Buffer> made = BufferBuilder().SetSize(64u).Build(device, allocator);
 *   if (!made) return made.GetError();
 *   Buffer buffer = std::move(*made);
 *
 *   // A value that goes into a member: one line.
 *   return BufferBuilder().SetSize(64u).Build(device, allocator).MoveInto(buffer_);
 *
 *   // Your own failure, logged where it is found; success.
 *   return Failed(ErrorCode::InvalidArgument, "the mesh has no vertices");
 *   return Ok();
 * @endcode
 * A Setup of several steps reads best as Framework::RunSteps (Framework/Steps.hpp): one lambda per step, the first
 * failure logged once with the step's name. A raw Vulkan call becomes a Result with Call (below). The engine's own
 * code uses macros for the same (frg/src/Core/Macros.hpp), which apps never see.
 */
#pragma once

#include <cstdint>
#include <functional>
#include <source_location>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <vulkan/vulkan_core.h>

#include <Core/Log.hpp>

namespace FRG::Core
{

/// @brief What went wrong, in a form callers can branch on.
enum class ErrorCode
{
    None = 0,
    LoaderTooOld,        ///< The Vulkan loader predates our floor version.
    VariantMismatch,     ///< A version word carried a non-zero variant.
    ExtensionMissing,    ///< A required instance or device extension is absent.
    LayerMissing,        ///< A required layer is absent.
    NoSuitableDevice,    ///< No physical device met the requirements.
    FeatureUnsupported,  ///< A requested feature is not available.
    OutOfMemory,         ///< Host or device allocation failed.
    FileNotFound,        ///< A shader or cache file could not be opened.
    InvalidSpirv,        ///< A SPIR-V module failed validation or parsing.
    VulkanCallFailed,    ///< A negative VkResult: the call failed. Vk() says which.
    DeviceLostDuringWait,///< VK_ERROR_DEVICE_LOST while waiting. Unrecoverable.
    InvalidArgument,     ///< The caller passed something incoherent.
    NotSupported,        ///< Valid request, unsupported on this device.
    ValidationFailed,    ///< The call returned success, but the validation layer reported an error during it.
    ShaderCompileFailed, ///< GLSL did not compile. The detail is the compiler's messages.
    WindowMinimized,     ///< The surface is 0 x 0: wait until the window has a size, then try again.
    Timeout,             ///< A wait ran out of time. Not a failure and never logged as one: wait again, or do other work first.
    StepFailed,          ///< A step returned false (Result<void>'s bool constructor): its own error was logged where it happened.
};

/// @brief   The code's name as written: "FileNotFound", "ValidationFailed".
[[nodiscard]] std::string_view NameOf(ErrorCode code) noexcept;

/**
 * @brief   What went wrong, where, and what was being attempted when it did.
 * @details The code is for the program to branch on; the detail and the chain are for the person
 *          reading the log. Where the error was made is captured by a default argument —
 *          std::source_location, as the log does — and each Context() on its way up adds a frame
 *          saying what the caller was doing, and where:
 *
 *              building the shadow pipeline  (Renderer.cpp:57)
 *              <- loading shaders/shadow.frag  (Shader.cpp:31)
 *              <- FileNotFound: shaders/shadow.frag  (File.cpp:18)
 */
class Error final
{
public:
    /// One step on the error's way up: what the caller was attempting, and where.
    struct Frame final
    {
        std::string          what;
        std::source_location where;
    };

    Error() = default;

    Error(ErrorCode code, std::string detail,
          std::source_location where = std::source_location::current())
        : code_{code}, detail_{std::move(detail)}, where_{where} {}

    /// @brief A failed Vulkan call: the code, the call, and the VkResult it returned.
    Error(ErrorCode code, std::string detail, VkResult vk,
          std::source_location where = std::source_location::current())
        : code_{code}, detail_{std::move(detail)}, vk_{vk}, where_{where} {}

    [[nodiscard]] ErrorCode Code() const noexcept { return code_; }
    [[nodiscard]] const std::string& Detail() const noexcept { return detail_; }
    /// @brief The VkResult of a failed Vulkan call; VK_SUCCESS for any other error.
    [[nodiscard]] VkResult Vk() const noexcept { return vk_; }
    /// @brief Where the error was made.
    [[nodiscard]] const std::source_location& Where() const noexcept { return where_; }
    /// @brief The frames Context() added, in the order they were added: innermost first.
    [[nodiscard]] const std::vector<Frame>& Frames() const noexcept { return frames_; }

    /**
     * @brief   Adds what the caller was attempting — and where — as the error passes up.
     *          Returns the error, so `return result.GetError().Context("...")` reads as one step.
     */
    Error& Context(std::string what, std::source_location where = std::source_location::current()) &;
    Error&& Context(std::string what, std::source_location where = std::source_location::current()) &&;

    /**
     * @brief   The whole story, outermost first. With no frames, one line:
     *              "FileNotFound: shaders/shadow.frag  (File.cpp:18)"
     *          With frames, the last one added first, then each earlier one, then the error itself,
     *          every line after the first starting "<- ":
     *              "building the shadow pipeline  (Renderer.cpp:57)\n<- ... \n<- FileNotFound: ..."
     *          A Vulkan error adds its result: "VulkanCallFailed: vkCreateBuffer(...) -> VK_ERROR_OUT_OF_DEVICE_MEMORY".
     *          Each location is the file's name, not its directories, and the line.
     */
    [[nodiscard]] std::string ToString() const;

private:
    ErrorCode            code_{ErrorCode::None};
    std::string          detail_;
    VkResult             vk_{VK_SUCCESS};
    std::source_location where_{};
    std::vector<Frame>   frames_;
};

/// @brief   Streams an error into a log message: its ToString(), every line of the chain.
LogMessage& operator<<(LogMessage& message, const Error& error);
LogMessage& operator<<(LogMessage&& message, const Error& error);

template <typename T> class Result;
template <> class Result<void>;

/**
 * @brief   Holds either a @p T or an @ref Error.
 * @tparam  T  The success type. Use @c Result<void> for operations that
 *             succeed without producing a value.
 *
 * @note    Deliberately not @c std::expected, which is C++23. The interface is
 *          close enough that switching later is mechanical.
 */
template <typename T>
class Result final
{
public:
    /// @brief Constructs a success holding @p value.
    Result(T value) : storage_{std::move(value)} {}

    /// @brief Constructs a failure.
    Result(Error error) : storage_{std::move(error)} {}

    /// @brief True when this holds a value.
    [[nodiscard]] bool HasValue() const noexcept;

    /// @brief Same as @ref HasValue, for @c if (result) .
    [[nodiscard]] explicit operator bool() const noexcept;

    /**
     * @brief   The held value.
     * @warning A bug if @ref HasValue is false: std::get throws std::bad_variant_access, which
     *          nothing catches, and the program ends. Check first.
     *
     * @par What must hold
     * The @c & and @c const& overloads return references to the held value, not copies; the @c && one returns an rvalue
     * reference, so that moving a value out of a Result does not copy it. Without the @c const& overload, a Result held
     * by const reference could not be read at all.
     */
    [[nodiscard]] T& Value() &;
    [[nodiscard]] const T& Value() const &;
    [[nodiscard]] T&& Value() &&;

    /**
     * @brief   The held value, as std::optional and std::expected offer it: `result->Member()`,
     *          `*result`. A bug if @ref HasValue is false, exactly as Value() is.
     * @par What must hold
     * Each returns what the matching Value() overload returns; the pointer ones, its address.
     */
    [[nodiscard]] T* operator->();
    [[nodiscard]] const T* operator->() const;
    [[nodiscard]] T& operator*() &;
    [[nodiscard]] const T& operator*() const &;
    [[nodiscard]] T&& operator*() &&;

    /// @brief The held error. Undefined if @ref HasValue is true. The non-const overloads let a
    ///        caller add context on the way out: `return result.GetError().Context("...")`.
    [[nodiscard]] const Error& GetError() const &;
    [[nodiscard]] Error& GetError() &;
    [[nodiscard]] Error&& GetError() &&;

    /**
     * @brief   Chains a function that itself returns a Result, short-circuiting
     *          on error.
     * @details Optional: no lesson's tests need it, and `TestEngine.bat bonus`
     *          checks it. Useful for a linear sequence of fallible steps;
     *          awkward when later steps need earlier values, which is most
     *          initialisation.
     *
     * @par What must hold
     * If this holds a value, @p f is called with it and what @p f returns is returned. If it holds an error, @p f is
     * not called at all, and that error is returned in @p f's Result type.
     */
    template <typename F>
    [[nodiscard]] auto AndThen(F&& f) && -> decltype(f(std::declval<T&&>()));

    /**
     * @brief   The value if present, otherwise @p fallback.
     * @par What must hold
     * It takes @p fallback by value and returns by value, so a caller can pass a temporary without it dangling.
     */
    [[nodiscard]] T ValueOr(T fallback) const;

    /**
     * @brief   Moves the value into @p destination and returns success; or returns the error, untouched.
     * @details For setup code that keeps what it makes in members, one line per thing made:
     *              return Buffer::Create(device, allocator, desc).MoveInto(vertices_);
     *          Optional: `auto made = ...; if (!made) return made.GetError(); vertices_ = std::move(*made);`
     *          says the same in three lines.
     *
     * @par What must hold
     * It uses the Result up (`&&`). On success @p destination is move-assigned the value: a move-only value works,
     * and nothing is copied. On failure @p destination is not touched, and the error comes back as it was: the same
     * code, detail and frames, not logged again.
     */
    template <typename U>
    [[nodiscard]] Result<void> MoveInto(U& destination) &&;

private:
    std::variant<T, Error> storage_;
};

/// @brief Specialisation for operations that produce no value.
template <>
class Result<void> final
{
public:
    Result() = default;
    Result(Error error) : error_{std::move(error)} {}

    /**
     * @brief   A step's verdict: true is success; false is an Error with the code StepFailed.
     * @details So that a function returning Result<void> can run its steps in order and stop at the first that fails:
     *              return CreateDevice() && CreateBuffers() && CreatePipeline();
     *          Inside `&&` each Result turns into a bool (its explicit operator bool), the built-in `&&` stops at the
     *          first false, and the bool it gives comes back here. What the failed step's error said is not carried,
     *          so it reaches the log only where it was logged when it happened: Failed (below) logs its error, and so
     *          do many of the framework's functions, but not every one. Where the error itself matters, return the
     *          Result as it is, or use RunSteps (Lesson 37), which logs the failed step's error with its name.
     *
     * @par What must hold
     * The StepFailed error's detail is "an earlier step failed: its error was logged where it happened", and it
     * records @p where: the line that turned the false into a Result.
     */
    Result(bool succeeded, std::source_location where = std::source_location::current());

    /// Anything else that converts to bool (a pointer, a number) must not become a Result: `return pointer;` would
    /// compile and quietly mean "not null". Overload resolution picks this exact match over the conversion to bool,
    /// and it is deleted, so such a line does not compile.
    template <typename Other>
    Result(Other, std::source_location = std::source_location::current()) = delete;

    [[nodiscard]] bool HasValue() const noexcept;
    [[nodiscard]] explicit operator bool() const noexcept;
    [[nodiscard]] const Error& GetError() const & noexcept { return error_; }
    [[nodiscard]] Error& GetError() & noexcept { return error_; }
    [[nodiscard]] Error&& GetError() && noexcept { return std::move(error_); }

private:
    Error error_;
};

/// @brief   Success, for a function that returns Result<void>: `return Ok();`.
[[nodiscard]] Result<void> Ok() noexcept;

/**
 * @brief   A failure found in your own code, for a function that returns Result<void>: makes the error, logs it once
 *          (level Error, category "Failed", at @p where), and returns it.
 * @details It logs because it is where the failure is found, the engine's rule: a step whose error is lost on its
 *          way up (`A() && B()` keeps only true or false) has still said what went wrong.
 *
 * @par What must hold
 * The error has @p code, @p detail and @p where, and no frames. Exactly one record is logged, and its text is the
 * error's ToString().
 */
[[nodiscard]] Result<void> Failed(ErrorCode code, std::string detail,
                                  std::source_location where = std::source_location::current());

/// @brief Builds a failed Result without naming the type twice.
template <typename T>
[[nodiscard]] Result<T> Fail(ErrorCode code, std::string detail,
                             std::source_location where = std::source_location::current())
{
    return Result<T>{Error{code, std::move(detail), where}};
}

/**
 * @brief   Calls a Vulkan function and turns what it returns into a Result, for code that calls Vulkan itself:
 *          `Core::Call("vkCreateQueryPool", [&] { return vkCreateQueryPool(device, &info, nullptr, &pool); })`.
 * @details A negative VkResult is Error{VulkanCallFailed, @p name, the result}; a positive one (VK_INCOMPLETE,
 *          VK_SUBOPTIMAL_KHR) is not a failure. If the validation layer reported an error during the call (counted on
 *          this thread by the log, before and after it), the call succeeded but is still Error{ValidationFailed}, with
 *          the layer's message. The lambda is what lets it count before the call. The error is not logged here: it
 *          is returned, as any other.
 */
template <typename Function>
[[nodiscard]] Result<void> Call(std::string_view name, Function&& call,
                                std::source_location where = std::source_location::current())
{
    const uint64_t before = ValidationErrorsOnThisThread();
    const VkResult result = std::forward<Function>(call)();
    if (result < 0)
        return Result<void>{Error{ErrorCode::VulkanCallFailed, std::string(name), result, where}};
    if (ValidationErrorsOnThisThread() != before)
        return Result<void>{Error{ErrorCode::ValidationFailed, std::string(name) + ": " + LastValidationErrorOnThisThread(), where}};
    return Ok();
}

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

template <typename T> bool Result<T>::HasValue() const noexcept { return storage_.index()==0u; }
template <typename T> Result<T>::operator bool() const noexcept { return HasValue(); }
template <typename T> T& Result<T>::Value() & { return std::get<T>(storage_); }
template <typename T> const T& Result<T>::Value() const & { return std::get<T>(storage_); }
template <typename T> T&& Result<T>::Value() && { return std::get<T>(std::move(storage_)); }
template <typename T> const Error& Result<T>::GetError() const & { return std::get<Error>(storage_); }
template <typename T> Error& Result<T>::GetError() & { return std::get<Error>(storage_); }
template <typename T> Error&& Result<T>::GetError() && { return std::get<Error>(std::move(storage_)); }
template <typename T> T* Result<T>::operator->() { return &std::get<T>(storage_); }
template <typename T> const T* Result<T>::operator->() const { return &std::get<T>(storage_); }
template <typename T> T& Result<T>::operator*() & { return std::get<T>(storage_); }
template <typename T> const T& Result<T>::operator*() const & { return std::get<T>(storage_); }
template <typename T> T&& Result<T>::operator*() && { return std::get<T>(std::move(storage_)); }
template <typename T> T Result<T>::ValueOr(T f) const { return HasValue()?std::get<T>(storage_):std::move(f); }
template <typename T> template <typename F>
auto Result<T>::AndThen(F&& f) && -> decltype(f(std::declval<T&&>())) {
    using R = decltype(f(std::declval<T&&>()));
    if (HasValue()) { return f(std::move(std::get<T>(storage_))); }
    return R{std::get<Error>(storage_)};
}
inline bool Result<void>::HasValue() const noexcept { return error_.Code()==ErrorCode::None; }
inline Result<void>::operator bool() const noexcept { return HasValue(); }
template <typename T> template <typename U>
Result<void> Result<T>::MoveInto(U& destination) && {
    if (!HasValue()) return Result<void>{std::get<Error>(std::move(storage_))};
    destination = std::get<T>(std::move(storage_));
    return {};
}


} // namespace FRG::Core
