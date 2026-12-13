// Lesson 72's traces, each with a check for every state its comments claim (frgtools/traces.py 72 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. This is a testing lesson: the traces call the
// code under test, PrefixSum (the course's testing/72-stress-and-hazards/subject/PrefixSum.cpp), from outside, and what
// each planted bug (planted/01.cpp to 11.cpp) does with the same calls. Each planted file is compiled here as it is,
// with the macro Subject renamed to Bug01 ... Bug11 and the subject's class declared again inside that namespace
// (renders/PrefixSumClass.hpp, a copy of the header's class), so the CHECK lines can call it beside the correct one; no
// variants.py VARIANTS are needed. renders/PrefixSum.hpp and PrefixSumSpirv.hpp let a planted file's #include find the
// subject's headers. renders/GpuKit.hpp stands in for frg/tests/GpuKit.hpp, which needs doctest: the same kit (the
// validation layer on, no feature turned on, the tests' messenger, which stops every call the layer reports; with
// MakeKit's third argument, synchronization validation with syncval_shader_accesses_heuristic on). Run on this
// machine's lavapipe (llvmpipe, LLVM 21.1.7, Vulkan 1.4.318) with the validation layer 1.4.357 through the reference
// engine. What a wrong test does is measured by the judge itself: renders/matrix.out, matrix-kept/, narrow.out.
#include "GpuKit.hpp"
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/subject/PrefixSum.cpp"
// Each bug: FRG_PREFIX_SCAN cleared (bugs 03 and 04 define it; the others take PrefixSum.cpp's default again), the
// namespace Subject renamed, the class declared in it, then the planted file.
#undef FRG_PREFIX_SCAN
#define Subject Bug01
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/01.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug02
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/02.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug03
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/03.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug04
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/04.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug05
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/05.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug06
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/06.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug07
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/07.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug08
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/08.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug09
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/09.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug10
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/10.cpp"
#undef Subject
#undef FRG_PREFIX_SCAN
#define Subject Bug11
namespace Subject {
#include "PrefixSumClass.hpp"
}
#include "C:/home/you/gpud-course/testing/72-stress-and-hazards/planted/11.cpp"
#undef Subject

using namespace FRG::Core;
// The page's PrefixSum. A bite run (SCR/bite*.out) replaces this one line with a planted bug's.
using Subject::PrefixSum;

namespace
{
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

using Sums = std::vector<uint32_t>;
Sums Totals(const Sums& v)
{
    Sums t(v.size());
    uint32_t s = 0u;
    for (size_t i = 0; i < v.size(); ++i) t[i] = s += v[i];
    return t;
}
Sums Random(uint32_t count, uint32_t seed)
{
    std::mt19937 random(seed);
    Sums v(count);
    for (uint32_t& e : v) e = static_cast<uint32_t>(random());
    return v;
}
Sums Ramp(uint32_t from, uint32_t step, uint32_t count)
{
    Sums v(count);
    for (uint32_t i = 0; i < count; ++i) v[i] = from + i * step;
    return v;
}
// How many sums differ from the right ones, and the first place that does (count if none); -1 for an error.
struct Diff { long long wrong; size_t first; };
Diff Compare(const Result<Sums>& got, const Sums& want)
{
    if (!got || got->size() != want.size()) return {-1, 0};
    Diff d{0, want.size()};
    for (size_t i = 0; i < want.size(); ++i)
        if ((*got)[i] != want[i] && d.wrong++ == 0) d.first = i;
    return d;
}
bool Right(const Result<Sums>& got, const Sums& want) { return Compare(got, want).wrong == 0; }
bool Invalid(const Result<Sums>& r) { return !r && r.GetError().Code() == ErrorCode::InvalidArgument; }
bool Invalid(const Result<void>& r) { return !r && r.GetError().Code() == ErrorCode::InvalidArgument; }
bool AllZero(const Result<Sums>& r) { if (!r) return false; for (uint32_t x : *r) if (x) return false; return true; }
// Run of count random values on a new P of capacity 4096.
template <class P> Result<Sums> Fresh(FRG::Test::Kit& kit, uint32_t count, Sums* values = nullptr)
{
    Result<P> p = P::Create(kit, 4096u);
    if (!p) return p.GetError();
    Sums v = Random(count, count);
    if (values) *values = v;
    return p->Run(v);
}
// The same run, compared with its right sums inside (an argument list may be evaluated in any order).
template <class P> Diff Diffs(FRG::Test::Kit& kit, uint32_t count)
{
    Sums v;
    Result<Sums> got = Fresh<P>(kit, count, &v);
    return Compare(got, Totals(v));
}
} // namespace

// =====================================================================================================================
// Step 1: 130 values of 1, three groups; the sums at 64 and 129.
TRACE(byhand_step1_numbers)
{
    auto kit = FRG::Test::MakeKit();
    Result<PrefixSum> prefix = PrefixSum::Create(*kit, 4096u);
    Result<Sums> got = prefix->Run(Sums(130u, 1u));
    CHECK(got && got->size() == 130u && (*got)[63] == 64u && (*got)[64] == 65u && (*got)[129] == 130u);
    CHECK(1u + 64u == 65u && 2u + 128u == 130u && 64u + 64u + 2u == 130u);
    CHECK(Right(got, Ramp(1u, 1u, 130u)));
}

// =====================================================================================================================
// Step 8: Create, Run, the wrap, the two ends.
TRACE(step8_counts)
{
    auto kit = FRG::Test::MakeKit();                                                                     //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                                        //~
    Result<PrefixSum> prefix = PrefixSum::Create(*kit, 4096u);      // prefix: a PrefixSum for up to 4096 values
    CHECK(prefix && prefix->Capacity() == 4096u);
    std::vector<uint32_t> values = {3u, 1u, 4u};
    Result<std::vector<uint32_t>> got = prefix->Run(values);        // got: 3, 4, 8
    CHECK(got && (*got == Sums{3u, 4u, 8u}));
    std::vector<uint32_t> big = {4294967295u, 2u};
    Result<std::vector<uint32_t>> wrapped = prefix->Run(big);       // wrapped: 4294967295, 1
    CHECK(wrapped && (*wrapped == Sums{4294967295u, 1u}));
    Result<std::vector<uint32_t>> none = prefix->Run({});           // none: a success, holding no sums
    CHECK(none && none->empty());
    std::vector<uint32_t> tooMany(4097u, 1u);
    Result<std::vector<uint32_t>> refused = prefix->Run(tooMany);   // refused: an error, InvalidArgument
    CHECK(Invalid(refused));
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 8's table, its two sentences and its By-hand answers: bugs 03, 05, 08, 09, and 04 on one object.
TRACE(byhand_step8_table)
{
    auto kit = FRG::Test::MakeKit();
    for (uint32_t n : {8u, 9u, 64u, 65u})
    {
        Sums v;
        CHECK(Diffs<Subject::PrefixSum>(*kit, n).wrong == 0);           // correct: right
    }
    // bug 03: right at 8; at 9, 64 and 65 the first wrong sum is at 8
    {
        Sums v;
        CHECK(Diffs<Bug03::PrefixSum>(*kit, 8u).wrong == 0);
        for (uint32_t n : {9u, 64u, 65u})
        {
            Result<Sums> g = Fresh<Bug03::PrefixSum>(*kit, n, &v);
            const Diff d = Compare(g, Totals(v));
            CHECK(d.wrong > 0 && d.first == 8u);
        }
    }
    // bug 05: all 0 at 8 and 9; right at 64; at 65 the sum at 64 is 0, and only it is wrong
    {
        Sums v;
        CHECK(AllZero(Fresh<Bug05::PrefixSum>(*kit, 8u, &v)) && AllZero(Fresh<Bug05::PrefixSum>(*kit, 9u, &v)));
        CHECK(Diffs<Bug05::PrefixSum>(*kit, 64u).wrong == 0);
        Result<Sums> g = Fresh<Bug05::PrefixSum>(*kit, 65u, &v);
        const Diff d = Compare(g, Totals(v));
        CHECK(d.wrong == 1 && d.first == 64u && (*g)[64] == 0u && Totals(v)[64] != 0u);
    }
    // the ends: bug 08 a success of 4096 sums for 4097 values; bug 09 InvalidArgument for none
    {
        Result<Bug08::PrefixSum> b08 = Bug08::PrefixSum::Create(*kit, 4096u);
        Result<Sums> r = b08->Run(Sums(4097u, 1u));
        CHECK(r && r->size() == 4096u);
        Result<Bug09::PrefixSum> b09 = Bug09::PrefixSum::Create(*kit, 4096u);
        CHECK(Invalid(b09->Run({})));
        CHECK(Invalid(Subject::PrefixSum::Create(*kit, 4096u)->Run(Sums(4097u, 1u))));
    }
    // Q1: at 64, 128, 192 and 4096 bug 05 is right and bug 03 is wrong
    for (uint32_t n : {64u, 128u, 192u, 4096u})
    {
        Sums v;
        CHECK(Diffs<Bug05::PrefixSum>(*kit, n).wrong == 0);
        CHECK(Diffs<Bug03::PrefixSum>(*kit, n).wrong > 0);
    }
    // Q2: from 1 to 8, bug 05's sums are all 0 and bug 03's right
    for (uint32_t n = 1u; n <= 8u; ++n)
    {
        Sums v;
        CHECK(AllZero(Fresh<Bug05::PrefixSum>(*kit, n, &v)));
        CHECK(Diffs<Bug03::PrefixSum>(*kit, n).wrong == 0);
    }
    // Q3: bug 04, 65 values after 64 on one object: wrong at 64; on a new object right
    {
        Result<Bug04::PrefixSum> one = Bug04::PrefixSum::Create(*kit, 4096u);
        const Sums a = Random(64u, 64u), b = Random(65u, 65u);
        CHECK(Right(one->Run(a), Totals(a)));
        const Diff d = Compare(one->Run(b), Totals(b));
        CHECK(d.wrong > 0 && d.first == 64u);
        Sums v;
        CHECK(Diffs<Bug04::PrefixSum>(*kit, 65u).wrong == 0);
    }
}

// =====================================================================================================================
// Step 9: one object, two lists in turn.
TRACE(step9_runs)
{
    auto kit = FRG::Test::MakeKit();                                                                     //~
    Result<PrefixSum> prefix = PrefixSum::Create(*kit, 1000u);      // one PrefixSum, kept for every run
    CHECK(prefix && prefix->Capacity() == 1000u);
    std::vector<uint32_t> twos(65u, 2u), ones(65u, 1u);
    Result<std::vector<uint32_t>> first = prefix->Run(twos);        // first: 2, 4, 6 ... 130
    CHECK(Right(first, Ramp(2u, 2u, 65u)));
    Result<std::vector<uint32_t>> second = prefix->Run(ones);       // second: 1, 2, 3 ... 65: nothing of the first left
    CHECK(Right(second, Ramp(1u, 1u, 65u)));
}

// Step 9's table: bugs 04 and 07, twos then ones, and ones then ones.
TRACE(byhand_step9_table)
{
    auto kit = FRG::Test::MakeKit();
    const Sums twos(65u, 2u), ones(65u, 1u);
    {
        Result<Bug04::PrefixSum> s = Bug04::PrefixSum::Create(*kit, 1000u);
        CHECK(Right(s->Run(twos), Ramp(2u, 2u, 65u)));
        Result<Sums> second = s->Run(ones);
        const Diff d = Compare(second, Ramp(1u, 1u, 65u));
        CHECK(d.wrong == 1 && d.first == 64u && (*second)[64] == 193u);
    }
    {
        Result<Bug04::PrefixSum> s = Bug04::PrefixSum::Create(*kit, 1000u);
        CHECK(Right(s->Run(ones), Ramp(1u, 1u, 65u)));
        Result<Sums> second = s->Run(ones);
        const Diff d = Compare(second, Ramp(1u, 1u, 65u));
        CHECK(d.wrong == 1 && d.first == 64u && (*second)[64] == 129u);
    }
    {
        Result<Bug07::PrefixSum> s = Bug07::PrefixSum::Create(*kit, 1000u);
        CHECK(Right(s->Run(twos), Ramp(2u, 2u, 65u)));
        CHECK(Right(s->Run(ones), Ramp(2u, 2u, 65u)));                     // the twos kept
    }
    {
        Result<Bug07::PrefixSum> s = Bug07::PrefixSum::Create(*kit, 1000u);
        CHECK(Right(s->Run(ones), Ramp(1u, 1u, 65u)));
        CHECK(Right(s->Run(ones), Ramp(1u, 1u, 65u)));
    }
}

// =====================================================================================================================
// Step 10: the layer's synchronization checks, one run.
TRACE(step10_layer)
{
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                                        //~
    {                                                                                                    //~
    bool layer = FRG::Test::ValidationLayerAvailable();             // layer: true here: the Vulkan SDK installs it
    CHECK(layer);
    auto watched = FRG::Test::MakeKit({}, false, true);             // watched: a kit whose layer checks every barrier too
    CHECK(watched->gpu.instance.HasExtension("VK_EXT_validation_features"));
    Result<PrefixSum> prefix = PrefixSum::Create(*watched, 1000u);
    std::vector<uint32_t> values(1000u, 1u);
    Result<std::vector<uint32_t>> got = prefix->Run(values);        // got: 1, 2, 3 ... 1000; no validation error
    CHECK(Right(got, Ramp(1u, 1u, 1000u)));
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
    }                                                                                                    //~
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 10's table and Step 3: bugs 01 and 02 under the tests' messenger, with synchronization validation: 2 errors,
// each group keeps pass 1's own totals (pass 2's dispatch stopped); on the plain kit, right and 0 errors.
template <class P> void Step10Row(bool sync, uint64_t wantErrors, bool wantRight)
{
    const uint64_t before = ValidationErrorsOnThisThread();
    Result<Sums> got = Sums{};
    {
        auto kit = FRG::Test::MakeKit({}, false, sync);
        Result<P> prefix = P::Create(*kit, 1000u);
        got = prefix->Run(Sums(1000u, 1u));
    }
    CHECK(ValidationErrorsOnThisThread() - before == wantErrors);
    if (wantRight) { CHECK(Right(got, Ramp(1u, 1u, 1000u))); return; }
    Sums local(1000u);
    for (uint32_t i = 0; i < 1000u; ++i) local[i] = i % 64u + 1u;          // 1 to 64, then each group from 1 again
    CHECK(Right(got, local));
    const Diff d = Compare(got, Ramp(1u, 1u, 1000u));
    CHECK(d.first == 64u && d.wrong == 936);                                 // matrix-kept/01.out: at 64, 936 of 1000
}
TRACE(byhand_step10_table)
{
    Step10Row<Bug01::PrefixSum>(true, 2u, false);
    Step10Row<Bug02::PrefixSum>(true, 2u, false);
    Step10Row<Bug01::PrefixSum>(false, 0u, true);
    Step10Row<Subject::PrefixSum>(true, 0u, true);
}

// =====================================================================================================================
// Step 11: Write, Record twice in one command buffer, Read; the two refusals.
TRACE(step11_twice)
{
    auto kit = FRG::Test::MakeKit({}, false, true);                                                      //~
    const uint64_t errorsBefore = ValidationErrorsOnThisThread();                                        //~
    Result<PrefixSum> prefix = PrefixSum::Create(*kit, 1000u);
    std::vector<uint32_t> values = {3u, 1u, 4u};
    prefix->Write(values);                                          // the input buffer starts 3, 1, 4
    FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
        Result<void> once = prefix->Record(cb, 3u);                 // once: a success
        CHECK(once.HasValue());
        Result<void> again = prefix->Record(cb, 3u);                // again: a success, recorded after the first
        CHECK(again.HasValue());
    });                                                             // submitted, and its fence waited for
    std::vector<uint32_t> sums = prefix->Read(3u);                  // sums: 3, 4, 8
    CHECK((sums == Sums{3u, 4u, 8u}));
    FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
        Result<void> zero = prefix->Record(cb, 0u);                 // zero: an error, InvalidArgument
        CHECK(Invalid(zero));
        Result<void> above = prefix->Record(cb, 1001u);             // above: an error, InvalidArgument
        CHECK(Invalid(above));
    });
    CHECK(ValidationErrorsOnThisThread() == errorsBefore);
}

// Step 11's table: 1000 values of 1, a count of 1000, synchronization validation, the tests' messenger. Run twice
// (once a submission) and Record twice in one; bug 06's second pass 2 adds the totals before each group again
// (65 + 64 = 129 at 64). Bugs 10 and 11 record a refused count; bug 04 recorded twice is wrong from 64.
template <class P> void Step11Row(uint64_t wantOnceErrors, uint64_t wantTwiceErrors, bool twiceRight)
{
    auto kit = FRG::Test::MakeKit({}, false, true);
    Result<P> prefix = P::Create(*kit, 1000u);
    const Sums ones(1000u, 1u), right = Ramp(1u, 1u, 1000u);
    const uint64_t e0 = ValidationErrorsOnThisThread();
    CHECK(Right(prefix->Run(ones), right) && Right(prefix->Run(ones), right));
    const uint64_t e1 = ValidationErrorsOnThisThread();
    CHECK(e1 - e0 == wantOnceErrors);
    prefix->Write(ones);
    FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
        CHECK(prefix->Record(cb, 1000u).HasValue());
        CHECK(prefix->Record(cb, 1000u).HasValue());
    });
    CHECK(ValidationErrorsOnThisThread() - e1 == wantTwiceErrors);
    const Sums got = prefix->Read(1000u);
    if (twiceRight) { CHECK(got == right); return; }
    Sums again(1000u);
    for (uint32_t i = 0; i < 1000u; ++i) again[i] = i + 1u + 64u * (i / 64u);
    CHECK(got == again && got[64] == 129u);
}
TRACE(byhand_step11_table)
{
    Step11Row<Subject::PrefixSum>(0u, 0u, true);
    Step11Row<Bug06::PrefixSum>(0u, 2u, false);
    auto kit = FRG::Test::MakeKit({}, false, true);
    Result<Bug10::PrefixSum> b10 = Bug10::PrefixSum::Create(*kit, 1000u);
    Result<Bug11::PrefixSum> b11 = Bug11::PrefixSum::Create(*kit, 1000u);
    FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
        CHECK(b10->Record(cb, 0u).HasValue());
        CHECK(b11->Record(cb, 1001u).HasValue());
    });
    // By hand: the correct code refuses both counts before its first command, even given VK_NULL_HANDLE
    Result<Subject::PrefixSum> good = Subject::PrefixSum::Create(*kit, 1000u);
    CHECK(Invalid(good->Record(VK_NULL_HANDLE, 0u)) && Invalid(good->Record(VK_NULL_HANDLE, 1001u)));
    // By hand: bug 04 recorded twice in one command buffer, wrong from 64
    Result<Bug04::PrefixSum> b04 = Bug04::PrefixSum::Create(*kit, 1000u);
    const Sums v = Random(1000u, 4u);
    b04->Write(v);
    FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
        CHECK(b04->Record(cb, 1000u).HasValue());
        CHECK(b04->Record(cb, 1000u).HasValue());
    });
    const Diff d = Compare(b04->Read(1000u), Totals(v));
    CHECK(d.wrong == 936 && d.first == 64u);
}
