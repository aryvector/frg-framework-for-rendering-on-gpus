// ScopedHandle.hpp - a colleague's handle owner, from the tools team. Not yours: read it as you would read theirs.
// It owns an integer handle and destroys it with Deleter. Its own tests, in TheirTests.cpp, all pass.
#pragma once
#include <utility>

template <typename DeleterT>
class ScopedHandle
{
public:
    ScopedHandle() noexcept = default;
    ScopedHandle(int handle, DeleterT deleter) noexcept : handle_{handle}, deleter_{deleter} {}
    ~ScopedHandle() noexcept { Reset(); }

    ScopedHandle(const ScopedHandle&) = delete;
    ScopedHandle& operator=(const ScopedHandle&) = delete;

    ScopedHandle(ScopedHandle&& other) noexcept : handle_{other.handle_}, deleter_{std::move(other.deleter_)}
    {
        other.handle_ = 0;
    }

    // Destroy what we hold, then take theirs.
    ScopedHandle& operator=(ScopedHandle&& other) noexcept
    {
        Reset();
        handle_ = other.handle_;
        deleter_ = std::move(other.deleter_);
        other.handle_ = 0;
        return *this;
    }

    int Get() const noexcept { return handle_; }
    explicit operator bool() const noexcept { return handle_ != 0; }

    void Reset(int handle = 0) noexcept
    {
        if (handle == handle_) return;
        if (handle_ != 0) deleter_(handle_);
        handle_ = handle;
    }

private:
    int handle_ = 0;
    DeleterT deleter_{};
};
