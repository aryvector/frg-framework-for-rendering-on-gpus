// Check.hpp - given. TEST registers a test; CHECK records a failure with its line and carries on.
#pragma once
#include <cstdio>
#include <functional>
#include <vector>
struct TestEntry { const char* name; std::function<void(int&)> body; };
inline std::vector<TestEntry>& Tests() { static std::vector<TestEntry> t; return t; }
struct Register { Register(const char* n, std::function<void(int&)> b) { Tests().push_back({n, std::move(b)}); } };
#define TEST_CAT2(a, b) a##b
#define TEST_CAT(a, b) TEST_CAT2(a, b)
#define TEST(name) static void TEST_CAT(test_, __LINE__)(int& failures_); \
    static Register TEST_CAT(reg_, __LINE__)(name, TEST_CAT(test_, __LINE__)); static void TEST_CAT(test_, __LINE__)(int& failures_)
#define CHECK(x) do { if (!(x)) { std::printf("    line %d: CHECK(%s) failed\n", __LINE__, #x); ++failures_; } } while (0)
