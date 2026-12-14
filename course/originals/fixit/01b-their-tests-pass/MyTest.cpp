// MyTest.cpp - yours. Write one test that FAILS on their ScopedHandle and PASSES on your FRG::Core::UniqueHandle.
// The type is called Handle in both: Handle h(7, CountingDeleter{&destroyed}); as in TheirTests.cpp.
#include "Check.hpp"
#include "UnderTest.hpp"

TEST("my test")
{
    int destroyed = 0;
    // ...
}
