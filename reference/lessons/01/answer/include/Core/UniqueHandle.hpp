/**
 * @file    UniqueHandle.hpp
 * @brief   Sole-ownership wrapper for an opaque Vulkan handle.
 * @details Nearly every FRG resource type is built from this (MemoryAllocator
 *          and AccelerationStructure write their own destructor and moves).
 *          Design discussion and the reasoning behind each declaration:
 *          lessons/01-unique-handle.html
 */
#pragma once

#include <utility>

namespace FRG::Core
{

/**
 * @brief   Owns one handle and destroys it exactly once.
 *
 * @tparam  HandleT   The handle type, e.g. @c VkInstance. Must be copyable and
 *                    default-constructible; Vulkan handles are pointers or
 *                    64-bit integers, so both hold.
 * @tparam  DeleterT  A callable invoked as @c deleter(handle) to destroy it.
 *                    Stored by value, so it may carry context such as the
 *                    @c VkDevice a child object belongs to.
 *
 * @note    Non-copyable by design. Two owners of one handle means two destroy
 *          calls on it, which is a use-after-free inside the driver.
 */
template <typename HandleT, typename DeleterT>
class UniqueHandle final
{
public:
    using HandleType  = HandleT;
    using DeleterType = DeleterT;

    //------------------------------------------------------------------------
    // Construction and destruction
    //------------------------------------------------------------------------

    /// @brief Constructs an empty wrapper owning nothing.
    constexpr UniqueHandle() noexcept = default;

    /**
     * @brief   Takes ownership of @p handle.
     * @param   handle   The handle to own. May be null, giving an empty wrapper.
     * @param   deleter  Callable that destroys the handle.
     *
     * @par What must hold
     * The wrapper holds @p handle and @p deleter; unless ownership moves on,
     * @p handle is destroyed with @p deleter when the wrapper's life ends. It is
     * @c explicit so a bare handle never converts silently into an owner; the whole
     * point is that ownership transfer is visible at the call site.
     */
    explicit UniqueHandle(HandleT handle, DeleterT deleter) noexcept;

    /**
     * @brief   Destroys the owned handle, if any.
     * @warning Must never throw. A throwing destructor during stack unwinding
     *          terminates the process.
     *
     * @par What must hold
     * The deleter is called, once, only when a handle is actually held. Invoking a
     * Vulkan destroy function on a null handle is permitted by the spec, but the
     * guard also covers moved-from objects, where the deleter itself may be in a
     * moved-from state.
     */
    ~UniqueHandle() noexcept;

    //------------------------------------------------------------------------
    // Copying is forbidden, moving is the point
    //------------------------------------------------------------------------

    UniqueHandle(const UniqueHandle&)            = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    /**
     * @brief   Takes ownership from @p other, leaving it empty.
     * @post    @p other holds nothing and is safe to destroy.
     *
     * @par What must hold
     * This object holds @p other's handle and deleter. @p other is left holding a
     * null handle; otherwise both objects would destroy the same handle.
     *
     * @note    The @c noexcept here is a promise library code reads. A
     *          @c std::vector that grows moves its elements only if the move
     *          cannot throw or the type cannot be copied; this type cannot be
     *          copied, so it would move anyway, but without @c noexcept a move
     *          that threw would leave the vector half-moved. Lesson 01, Step 9.
     */
    UniqueHandle(UniqueHandle&& other) noexcept;

    /**
     * @brief   Destroys any currently owned handle, then takes @p other's.
     * @return  Reference to this object.
     *
     * @par What must hold
     * Self-assignment leaves the object unchanged, and owning its handle still.
     * Otherwise the handle held before is destroyed, exactly once, and @p other's
     * is adopted, with its deleter; @p other is left empty. The handle destroyed is
     * the old one, never the one just adopted.
     */
    UniqueHandle& operator=(UniqueHandle&& other) noexcept;

    //------------------------------------------------------------------------
    // Observers
    //------------------------------------------------------------------------

    /// @brief The owned handle, or a null handle when empty. Ownership is retained.
    [[nodiscard]] HandleT Get() const noexcept;

    /**
     * @brief   True when a handle is owned.
     * @note    Explicit so that @c handle + 1 and @c if (a == b) do not silently
     *          compile through an implicit conversion to @c bool. @c if (handle)
     *          still works, because that context converts explicitly.
     */
    [[nodiscard]] explicit operator bool() const noexcept;

    //------------------------------------------------------------------------
    // Ownership transfer
    //------------------------------------------------------------------------

    /**
     * @brief   Gives up ownership without destroying.
     * @return  The handle, now the caller's responsibility.
     * @post    This object holds nothing.
     *
     * @par What must hold
     * The handle returned is the one held, and the member is null afterwards, so
     * this object destroys nothing. The @c nodiscard reason exists because
     * @c handle.Release(); on its own line reads like a destroy call and is in fact
     * a leak.
     */
    [[nodiscard("ownership is transferred; dropping this leaks the handle")]]
    HandleT Release() noexcept;

    /**
     * @brief   Destroys any owned handle and optionally adopts a new one.
     * @param   handle  Replacement handle. Defaults to empty.
     *
     * @par What must hold
     * Resetting to the handle already held changes nothing: that handle is not
     * destroyed, and is still owned. Destroying then adopting the same value would
     * leave the object owning something already dead. Otherwise the handle held
     * before, if any, is destroyed, once, and @p handle is owned.
     */
    void Reset(HandleT handle = HandleT{}) noexcept;

    /**
     * @brief   Exchanges contents with @p other.
     * @note    Provided because the copy-and-swap idiom and several standard
     *          algorithms expect it. Move assignment can be written with it:
     *          move @p other into a local temporary, then swap with that
     *          temporary. Swapping with @p other itself is not enough: the
     *          old handle would be destroyed only when @p other dies, and the
     *          tests check that it is destroyed during the assignment.
     */
    void Swap(UniqueHandle& other) noexcept;

private:
    HandleT  handle_{};
    DeleterT deleter_{};
};

//----------------------------------------------------------------------------
// Definitions go below. Templates cannot live in a .cpp, because the compiler
// needs the body at every instantiation. That is not a FRG convention, it is
// how C++ templates work, and it is why this file has an implementation
// section while non-template headers will not.
//----------------------------------------------------------------------------

// YOUR IMPLEMENTATION GOES HERE.

//@@ step 5
template <typename HandleT, typename DeleterT>
UniqueHandle<HandleT, DeleterT>::UniqueHandle(HandleT handle, DeleterT deleter) noexcept
    : handle_{handle}, deleter_{deleter}
{
}

template <typename HandleT, typename DeleterT>
UniqueHandle<HandleT, DeleterT>::~UniqueHandle() noexcept
{
    if (handle_ != HandleT{})
        deleter_(handle_);
}
//@@ end

//@@ step 6
template <typename HandleT, typename DeleterT>
HandleT UniqueHandle<HandleT, DeleterT>::Get() const noexcept
{
    return handle_;
}

template <typename HandleT, typename DeleterT>
UniqueHandle<HandleT, DeleterT>::operator bool() const noexcept
{
    return handle_ != HandleT{};
}
//@@ end

//@@ step 7
template <typename HandleT, typename DeleterT>
HandleT UniqueHandle<HandleT, DeleterT>::Release() noexcept
{
    HandleT released = handle_;
    handle_ = HandleT{};
    return released;
}
//@@ end

//@@ step 9
template <typename HandleT, typename DeleterT>
UniqueHandle<HandleT, DeleterT>::UniqueHandle(UniqueHandle&& other) noexcept
    : handle_{other.handle_}, deleter_{std::move(other.deleter_)}
{
    other.handle_ = HandleT{};
}
//@@ end

//@@ step 10
template <typename HandleT, typename DeleterT>
UniqueHandle<HandleT, DeleterT>& UniqueHandle<HandleT, DeleterT>::operator=(UniqueHandle&& other) noexcept
{
    if (this != &other)
    {
        if (handle_ != HandleT{})
            deleter_(handle_);
        handle_       = other.handle_;
        deleter_      = std::move(other.deleter_);
        other.handle_ = HandleT{};
    }
    return *this;
}
//@@ end

//@@ step 11
template <typename HandleT, typename DeleterT>
void UniqueHandle<HandleT, DeleterT>::Reset(HandleT handle) noexcept
{
    if (handle == handle_)
        return;
    if (handle_ != HandleT{})
        deleter_(handle_);
    handle_ = handle;
}
//@@ end

//@@ step 12
template <typename HandleT, typename DeleterT>
void UniqueHandle<HandleT, DeleterT>::Swap(UniqueHandle& other) noexcept
{
    std::swap(handle_, other.handle_);
    std::swap(deleter_, other.deleter_);
}
//@@ end

} // namespace FRG::Core