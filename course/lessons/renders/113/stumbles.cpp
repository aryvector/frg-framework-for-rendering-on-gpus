// Lesson 113: what doctest prints for the two stumbles the hints of Steps 9 and 12 name, and what a WARN_MESSAGE that
// does not hold does to its test (Step 12). Each CHECK_MESSAGE fails on purpose, so that doctest prints its message:
// python stumbles.py <your course folder> > stumbles.out
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include <cstdint>
#include <string>
TEST_CASE("stumbles")
{
    const char* name = "firstQuery 4, queryCount 0";
    const std::string kept = name;
    const uint64_t w = 8u;
    CHECK_MESSAGE(false, name << ": a const char* first in the message");
    CHECK_MESSAGE(false, kept << ": a std::string first in the message");
    CHECK_MESSAGE(false, w * 8u << "-bit: arithmetic without parentheses");
    CHECK_MESSAGE(false, (w * 8u) << "-bit: arithmetic in parentheses");
}
TEST_CASE("a warning alone")
{
    WARN_MESSAGE(false, "a WARN_MESSAGE that does not hold");
}
