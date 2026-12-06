// Deleter.hpp - given. Counts how many times it is called, so a test can see every destroy.
#pragma once
struct CountingDeleter
{
    int* destroyed = nullptr;
    void operator()(int) const noexcept { ++*destroyed; }
};
