// TheirTests.cpp - the colleague's tests. All of them pass on their code.
#include "Check.hpp"
#include "UnderTest.hpp"

TEST("an owned handle is destroyed once")
{
    int destroyed = 0;
    {
        Handle h(7, CountingDeleter{&destroyed});
        CHECK(h.Get() == 7);
    }
    CHECK(destroyed == 1);
}
TEST("moving leaves the source empty")
{
    int destroyed = 0;
    {
        Handle a(7, CountingDeleter{&destroyed});
        Handle b(std::move(a));
        CHECK(!a);
        CHECK(b.Get() == 7);
    }
    CHECK(destroyed == 1);
}
TEST("move assignment destroys what the target held")
{
    int destroyed = 0;
    {
        Handle a(7, CountingDeleter{&destroyed});
        Handle b(8, CountingDeleter{&destroyed});
        b = std::move(a);
        CHECK(destroyed == 1);
        CHECK(b.Get() == 7);
    }
    CHECK(destroyed == 2);
}
TEST("reset to the same handle destroys nothing")
{
    int destroyed = 0;
    Handle h(7, CountingDeleter{&destroyed});
    h.Reset(7);
    CHECK(destroyed == 0);
}
