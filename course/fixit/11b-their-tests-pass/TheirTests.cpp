// TheirTests.cpp - the colleague's tests. All of them pass.
#include "Check.hpp"
#include "UnderTest.hpp"

TEST("a new list has the whole block free")
{
    FreeList list(1024);
    CHECK(list.TotalFree() == 1024);
    CHECK(list.RangeCount() == 1);
}
TEST("a range is taken from the front, aligned")
{
    FreeList list(1024);
    CHECK(list.Take(256, 256) == 0u);
    CHECK(list.Take(256, 256) == 256u);
    CHECK(list.TotalFree() == 512);
}
TEST("a request larger than the block is refused")
{
    FreeList list(1024);
    CHECK(!list.Take(2048, 1));
}
TEST("ranges given back merge with their neighbours")
{
    FreeList list(1024);
    const auto a = list.Take(256, 1), b = list.Take(256, 1);
    list.Give(*a, 256);
    list.Give(*b, 256);
    CHECK(list.RangeCount() == 1);
    CHECK(list.LargestFree() == 1024);
}
