// trace_support.hpp: the checks a lesson's renders/traces.cpp uses (maintainer/tools/traces.py builds and runs it).
//
//   TRACE(name) { ...the page's lines, each followed by its checks... }   a trace on the page, run
//   TRACE(byhand_x) { ... }        a By-hand answer or a table row, run but not on the page as code
//   CHECK(cond)                    what the page's comment claims, with the answer's code
//   WRONG("variant", cond)         what the page claims a wrong version does (renders/variants.py makes that version)
//   a line ending in //~           set-up the page introduces in words, or in an earlier block (not matched)
//   //== block name ... //== end   page code that is not inside a function (a class, a struct), compiled as it is
//
// traces.py drops the CHECK, WRONG and //~ lines of each TRACE and compares what is left, one indent removed, with a
// code block on the page, character for character. So every trace on a page is the code that ran.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace trace {
inline const char* Variant() { const char* v = std::getenv("TRACE_VARIANT"); return v ? v : ""; }
inline int& Failures() { static int n = 0; return n; }
inline int& Passes() { static int n = 0; return n; }
inline void Record(bool ok, const char* what, const char* file, int line)
{
    if (ok) { ++Passes(); return; }
    ++Failures();
    std::printf("  FAIL %s:%d: %s\n", file, line, what);
}
struct Entry { const char* name; void (*fn)(); };
inline std::vector<Entry>& Registry() { static std::vector<Entry> r; return r; }
struct Register { Register(const char* n, void (*f)()) { Registry().push_back({n, f}); } };
} // namespace trace

#define TRACE_CAT2(a, b) a##b
#define TRACE_CAT(a, b) TRACE_CAT2(a, b)
#define TRACE(name)                                                                                     \
    static void TRACE_CAT(trace_fn_, name)();                                                           \
    static ::trace::Register TRACE_CAT(trace_reg_, name){#name, &TRACE_CAT(trace_fn_, name)};           \
    static void TRACE_CAT(trace_fn_, name)()
// With the answer's code (no variant), every CHECK must hold; in a variant build CHECK is skipped, and so is any
// call written inside it: a step the trace needs (a Create, a Record) goes on a line of its own, never inside CHECK.
#define CHECK(cond) do { if (!*::trace::Variant()) ::trace::Record(static_cast<bool>(cond), #cond, __FILE__, __LINE__); } while (0)
// In the build of one wrong version, only that version's WRONG lines are checked.
#define WRONG(variant, cond) do { if (std::strcmp(::trace::Variant(), variant) == 0) ::trace::Record(static_cast<bool>(cond), "[" variant "] " #cond, __FILE__, __LINE__); } while (0)

int main()
{
    for (const auto& e : ::trace::Registry()) e.fn();
    const char* v = ::trace::Variant();
    std::printf("%s%s: %d checks held, %d failed\n", *v ? "variant " : "answer", v, ::trace::Passes(), ::trace::Failures());
    return ::trace::Failures() == 0 && ::trace::Passes() > 0 ? 0 : 1;
}
