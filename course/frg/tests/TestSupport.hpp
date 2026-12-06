/**
 * @file    TestSupport.hpp
 * @brief   Test macros that carry their own explanation and hint.
 * @details Each FRG_TEST registers a plain-language reason and a hint alongside
 *          the test body. The custom reporter prints them only when the test
 *          fails, so a passing run stays quiet and a failing one tells you what
 *          broke and what to think about.
 */
#pragma once

#include "doctest.h"

#include "../src/Core/Macros.hpp"   // the engine's macros, for the tests: they live in src/, where no app sees them

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace FRG::Test
{

struct TestMeta
{
    std::string why;
    std::string hint;
};

inline std::map<std::string, TestMeta>& MetaRegistry()
{
    static std::map<std::string, TestMeta> registry;
    return registry;
}

inline bool RegisterMeta(const char* title, const char* why, const char* hint)
{
    MetaRegistry()[title] = TestMeta{why, hint};
    return true;
}

/// Advisories are observations that do not fail the run. They flag code that
/// works but could be sturdier.
inline std::vector<std::string>& Advisories()
{
    static std::vector<std::string> notes;
    return notes;
}

inline void Advise(bool holds, const std::string& note)
{
    if (!holds) {
        Advisories().push_back(note);
    }
}

} // namespace FRG::Test

#define FRG_CAT_INNER(a, b) a##b
#define FRG_CAT(a, b) FRG_CAT_INNER(a, b)

/**
 * @brief Declares a test that carries its own failure explanation.
 * @param TITLE  Sentence describing the property under test.
 * @param WHY    Why the property matters, in plain language.
 * @param HINT   What to reconsider. Never the answer.
 */
#define FRG_TEST(TITLE, WHY, HINT)                                            \
    static const bool FRG_CAT(frgMeta_, __LINE__) =                           \
        ::FRG::Test::RegisterMeta(TITLE, WHY, HINT);                          \
    TEST_CASE(TITLE)

/// @brief Records a non-fatal observation about robustness.
#define FRG_ADVISE(COND, NOTE) ::FRG::Test::Advise((COND), (NOTE))

#include <Core/Log.hpp>
#include <Core/Result.hpp>

namespace FRG::Test
{
using namespace FRG::Core;
/**
 * @brief   For a test that makes a bug happen on purpose: while it lives, a failed FRG_ASSERT is recorded
 *          instead of stopping the program, and the log goes to a memory sink — so the CRITICAL line the
 *          assertion writes does not land in the middle of a passing test run. Both are restored when it
 *          goes out of scope, so no handler can leak into the next test.
 */
struct ExpectAssertions final
{
    std::vector<AssertionInfo>  fired;
    std::shared_ptr<MemorySink> sink = std::make_shared<MemorySink>();
    ExpectAssertions()
    {
        Log::Reset();
        Log::AddSink(sink);
        SetAssertHandler([this](const AssertionInfo& info) { fired.push_back(info); });
    }
    ~ExpectAssertions()
    {
        SetAssertHandler(nullptr);
        Log::Reset();
    }
    ExpectAssertions(const ExpectAssertions&) = delete;
    ExpectAssertions& operator=(const ExpectAssertions&) = delete;
    [[nodiscard]] size_t Count() const noexcept { return fired.size(); }
};
} // namespace FRG::Test
