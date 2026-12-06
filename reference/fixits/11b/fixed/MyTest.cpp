#include "Check.hpp"
#include "UnderTest.hpp"

TEST("a range that fits only before alignment is refused")
{
    FreeList list(512);
    CHECK(list.Take(100, 1) == 0u);          // the free range is now [100, 512): 412 bytes, starting unaligned
    CHECK(list.Take(256, 256) == 256u);      // aligned to 256: [256, 512) still fits
    FreeList other(512);
    CHECK(other.Take(100, 1) == 0u);
    CHECK(!other.Take(300, 256));            // aligned to 256 it would end at 556, past the block
}
