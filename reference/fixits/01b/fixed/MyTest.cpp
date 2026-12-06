// MyTest.cpp - yours. Write one test that FAILS on their ScopedHandle and PASSES on your FRG::Core::UniqueHandle.
// The type is called Handle in both: Handle h(7, CountingDeleter{&destroyed}); as in TheirTests.cpp.
#include "Check.hpp"
#include "UnderTest.hpp"

TEST("assigning a handle to itself keeps it")
{
    int destroyed = 0;
    {
        Handle h(7, CountingDeleter{&destroyed});
        Handle& same = h;            // two names for one object, as items[i] and items[j] are when i == j
        h = std::move(same);
        CHECK(h.Get() == 7);         // still owns its handle
        CHECK(destroyed == 0);       // and did not destroy it
    }
    CHECK(destroyed == 1);           // destroyed once, at the end
}
