// Lesson 113's traces, each with a check for every state its comments claim (frgtools/traces.py 113 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. This is a testing lesson: the traces call the
// code under test, QueryCopy (the course's testing/113-from-the-spec-to-a-test/subject/QueryCopy.cpp), from outside,
// and what each planted bug (planted/01.cpp to 15.cpp) does with the same calls. Each planted file is compiled here as
// it is, with the macro Subject renamed to Bug01 ... Bug15 and the subject's struct declared again inside that
// namespace (renders/QueryCopyStruct.hpp), so the CHECK lines can call it beside the correct one through As<>; no
// variants.py VARIANTS are needed. renders/QueryCopy.hpp lets a planted file's #include find the subject's header.
// renders/GpuKit.hpp stands in for frg/tests/GpuKit.hpp, which needs doctest: the same kit (the validation layer on,
// no feature turned on, the tests' messenger, which stops every call the layer reports), and GpuSupport.hpp's
// ValidationWatch. Steps 11 and 12 run on this machine's lavapipe (llvmpipe, LLVM 21.1.7, Vulkan 1.4.318) with the
// validation layer 1.4.357 through the reference engine. Base, k64, k32 and BrokenCopies are answer/MyTests.cpp's.
// What a wrong test does is measured by the judge itself: renders/matrix.out, matrix-kept/, narrow.out, lean.out.
#include "GpuKit.hpp"
#include "QueryCopy.hpp"
#include "trace_support.hpp"
#include <Profiling/Timestamps.hpp>
#include <Resources/Image.hpp>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/subject/QueryCopy.cpp"
namespace Bug01 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug01
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/01.cpp"
#undef Subject
namespace Bug02 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug02
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/02.cpp"
#undef Subject
namespace Bug03 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug03
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/03.cpp"
#undef Subject
namespace Bug04 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug04
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/04.cpp"
#undef Subject
namespace Bug05 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug05
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/05.cpp"
#undef Subject
namespace Bug06 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug06
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/06.cpp"
#undef Subject
namespace Bug07 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug07
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/07.cpp"
#undef Subject
namespace Bug08 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug08
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/08.cpp"
#undef Subject
namespace Bug09 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug09
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/09.cpp"
#undef Subject
namespace Bug10 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug10
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/10.cpp"
#undef Subject
namespace Bug11 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug11
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/11.cpp"
#undef Subject
namespace Bug12 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug12
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/12.cpp"
#undef Subject
namespace Bug13 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug13
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/13.cpp"
#undef Subject
namespace Bug14 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug14
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/14.cpp"
#undef Subject
namespace Bug15 {
#include "QueryCopyStruct.hpp"
}
#define Subject Bug15
#include "C:/home/you/gpud-course/testing/113-from-the-spec-to-a-test/planted/15.cpp"
#undef Subject

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Profiling;
using namespace Subject;

namespace
{
const int unbuffered = std::setvbuf(stdout, nullptr, _IONBF, 0);

// answer/MyTests.cpp's, as they are there
constexpr VkQueryResultFlags k64 = VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
constexpr VkQueryResultFlags k32 = VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
QueryCopy Base()
{
    QueryCopy c;
    c.type = VK_QUERY_TYPE_TIMESTAMP;
    c.poolQueries = 4u;
    c.firstQuery = 0u;
    c.queryCount = 4u;
    c.bufferSize = 128u;
    c.bufferUsage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    c.dstOffset = 8u;
    c.stride = 24u;
    c.flags = k64;
    return c;
}
struct Broken
{
    std::string name;
    QueryCopy copy;
    std::string vuid;
};
std::vector<Broken> BrokenCopies()
{
    std::vector<Broken> cases;
    auto add = [&](const char* name, const char* vuid, auto change) {
        QueryCopy c = Base();
        change(c);
        cases.push_back({name, c, vuid});
    };
    add("firstQuery 4, queryCount 0", "VUID-vkCmdCopyQueryPoolResults-firstQuery-09436",
        [](QueryCopy& c) { c.firstQuery = 4u, c.queryCount = 0u; });
    add("firstQuery 1, queryCount 4", "VUID-vkCmdCopyQueryPoolResults-firstQuery-09437", [](QueryCopy& c) { c.firstQuery = 1u; });
    add("queryCount 2, stride 0", "VUID-vkCmdCopyQueryPoolResults-queryCount-09438",
        [](QueryCopy& c) { c.queryCount = 2u, c.stride = 0u; });
    add("PARTIAL on a timestamp pool", "VUID-vkCmdCopyQueryPoolResults-queryType-09439",
        [](QueryCopy& c) { c.flags |= VK_QUERY_RESULT_PARTIAL_BIT; });
    add("dstOffset 128, queryCount 0", "VUID-vkCmdCopyQueryPoolResults-dstOffset-00819",
        [](QueryCopy& c) { c.dstOffset = 128u, c.queryCount = 0u; });
    add("32-bit values, dstOffset 2", "VUID-vkCmdCopyQueryPoolResults-flags-00822",
        [](QueryCopy& c) { c.flags = k32, c.dstOffset = 2u; });
    add("32-bit values, stride 22", "VUID-vkCmdCopyQueryPoolResults-flags-00822",
        [](QueryCopy& c) { c.flags = k32, c.stride = 22u; });
    add("64-bit values, dstOffset 4", "VUID-vkCmdCopyQueryPoolResults-flags-00823", [](QueryCopy& c) { c.dstOffset = 4u; });
    add("64-bit values, stride 20", "VUID-vkCmdCopyQueryPoolResults-flags-00823", [](QueryCopy& c) { c.stride = 20u; });
    add("a buffer of 95 bytes", "VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824", [](QueryCopy& c) { c.bufferSize = 95u; });
    add("a buffer of 88 bytes, enough without the availability", "VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824",
        [](QueryCopy& c) { c.bufferSize = 88u; });
    add("a buffer for TRANSFER_SRC only", "VUID-vkCmdCopyQueryPoolResults-dstBuffer-00825",
        [](QueryCopy& c) { c.bufferUsage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT; });
    return cases;
}

// A subject QueryCopy as a planted bug's own struct.
template <class T> T As(const QueryCopy& c)
{
    T t;
    t.type = c.type, t.poolQueries = c.poolQueries, t.firstQuery = c.firstQuery, t.queryCount = c.queryCount;
    t.bufferSize = c.bufferSize, t.bufferUsage = c.bufferUsage, t.dstOffset = c.dstOffset, t.stride = c.stride;
    t.flags = c.flags;
    return t;
}
#define BUG(N, FN, C) Bug##N::FN(As<Bug##N::QueryCopy>(C))
#define BUGREC(N, CB, POOL, BUF, C) Bug##N::RecordQueryCopy(CB, POOL, BUF, As<Bug##N::QueryCopy>(C))

bool EndsWith(const std::string& s, const std::string& e) { return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0; }
bool OneEnding(const std::vector<std::string>& p, const std::string& vuid) { return p.size() == 1u && EndsWith(p[0], "(" + vuid + ")"); }
const std::string V = "VUID-vkCmdCopyQueryPoolResults-";
QueryCopy With(void (*change)(QueryCopy&)) { QueryCopy c = Base(); change(c); return c; }

VkQueryPool MakePool(VkDevice d)
{
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qi.queryCount = 4u;
    VkQueryPool pool = VK_NULL_HANDLE;
    if (vkCreateQueryPool(d, &qi, nullptr, &pool) != VK_SUCCESS) FRG::Test::Stop("no query pool", "");
    return pool;
}
VkCommandBuffer Begin(FRG::Test::Kit& kit)
{
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = kit.pool->Handle();
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    if (vkAllocateCommandBuffers(kit.gpu.device.Handle(), &ai, &cmd) != VK_SUCCESS) FRG::Test::Stop("no command buffer", "");
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cmd, &bi);
    return cmd;
}
void EndAndFree(FRG::Test::Kit& kit, VkCommandBuffer cmd)
{
    vkEndCommandBuffer(cmd);
    vkFreeCommandBuffers(kit.gpu.device.Handle(), kit.pool->Handle(), 1u, &cmd);
}

// Step 11's two questions for one case and one RecordQueryCopy: errors while it records, errors and the last error's
// text for the copy recorded directly.
struct Asked { bool recorded; uint64_t whileRefused; uint64_t direct; std::string said; };
template <class Rec> Asked Ask(FRG::Test::Kit& kit, VkQueryPool pool, const QueryCopy& c, Rec rec)
{
    Buffer buffer = FRG::Test::MakeBuffer(kit, c.bufferSize, c.bufferUsage, MemoryUsage::DeviceLocal);
    VkCommandBuffer cmd = Begin(kit);
    Asked a{};
    {
        FRG::Test::ValidationWatch w;
        a.recorded = static_cast<bool>(rec(cmd, pool, buffer.Handle(), c));
        a.whileRefused = w.New();
    }
    FRG::Test::ValidationWatch w;
    vkCmdCopyQueryPoolResults(cmd, pool, c.firstQuery, c.queryCount, buffer.Handle(), c.dstOffset, c.stride, c.flags);
    EndAndFree(kit, cmd);
    a.direct = w.New();
    a.said = LastValidationErrorOnThisThread();
    return a;
}

// Step 12's run for one copy and one RecordQueryCopy: the buffer's bytes after it, and the four timestamps read the
// CPU's way.
struct Ran { bool recorded; std::vector<unsigned char> bytes; uint64_t stamps[4]; uint64_t errors; };
template <class Rec> Ran RunCopy(FRG::Test::Kit& kit, VkQueryPool pool, const QueryCopy& c, Rec rec)
{
    FRG::Test::ValidationWatch w;
    Buffer buffer = FRG::Test::MakeBuffer(kit, c.bufferSize, c.bufferUsage, MemoryUsage::HostVisible);
    std::memset(buffer.MappedData(), 0xAB, size_t(c.bufferSize));
    Ran r{};
    FRG::Test::Run(kit, [&](VkCommandBuffer cmd) {
        vkCmdResetQueryPool(cmd, pool, 0u, 4u);
        for (uint32_t q = 0u; q < 4u; ++q) vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, pool, q);
        r.recorded = static_cast<bool>(rec(cmd, pool, buffer.Handle(), c));
        RecordHostReadBarrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    const auto* b = static_cast<const unsigned char*>(buffer.MappedData());
    r.bytes.assign(b, b + c.bufferSize);
    vkGetQueryPoolResults(kit.gpu.device.Handle(), pool, 0u, 4u, sizeof(r.stamps), r.stamps, sizeof(uint64_t),
                          VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    r.errors = w.New();
    return r;
}
uint64_t Read(const Ran& r, size_t at, size_t w) { uint64_t v = 0u; std::memcpy(&v, r.bytes.data() + at, w); return v; }
// Every byte not in a query's value or availability still 0xAB, and every value and availability as they should be.
bool Right(const Ran& r, const QueryCopy& c)
{
    const size_t w = (c.flags & VK_QUERY_RESULT_64_BIT) ? 8u : 4u;
    std::vector<bool> mark(r.bytes.size(), false);
    for (uint32_t i = 0u; i < c.queryCount; ++i)
    {
        const size_t at = size_t(c.dstOffset + i * c.stride);
        const uint64_t want = w == 8u ? r.stamps[c.firstQuery + i] : (r.stamps[c.firstQuery + i] & 0xFFFFFFFFu);
        if (Read(r, at, w) != want || Read(r, at + w, w) == 0u) return false;
        for (size_t b = at; b < at + 2u * w; ++b) mark[b] = true;
    }
    for (size_t b = 0u; b < r.bytes.size(); ++b)
        if (!mark[b] && r.bytes[b] != 0xABu) return false;
    return true;
}
} // namespace

// =====================================================================================================================
// Steps 1 to 5: the arithmetic in the prose.
TRACE(byhand_arithmetic)
{
    CHECK(8u + 3u * 24u + 16u == 96u);           // the base's end (Steps 3, 4, 10)
    CHECK(8u + 4u * 24u == 104u);                // the layer's count, a whole stride each (Step 4), and bug 02's end
    CHECK(4u + 3u * 12u + 8u == 48u);            // the 32-bit copy's end (Steps 3, 10)
    CHECK(4u + 4u * 12u == 52u);                 // the layer's count for it
    CHECK(8u + 0u + 16u == 24u && 8u + 1u * 0u == 8u);   // one query, stride 0 (Step 4)
    CHECK(4u * 8u + 4u * 8u == 64u && 4u * 8u == 32u);  // 88 bytes: 8 + 3 * 24 + 8 = 88 without availability
    CHECK(8u + 3u * 24u + 8u == 88u);
    CHECK(QueryCopyEnd(Base()) == 96u && QueryResultBytes(k64) == 16u);
    CHECK(BUG(02, QueryCopyEnd, Base()) == 104u);
    // the base keeps every rule, and so do the eight cases the layer said nothing for, by QueryCopy too
    CHECK(QueryCopyProblems(Base()).empty());
    // two at once (Step 3): dstOffset 4 and a buffer of 91 bytes give two problems, 00823 then 00824
    QueryCopy two = Base();
    two.dstOffset = 4u, two.bufferSize = 91u;
    const std::vector<std::string> p = QueryCopyProblems(two);
    CHECK(p.size() == 2u && EndsWith(p[0], "flags-00823)") && EndsWith(p[1], "dstBuffer-00824)"));
}

// =====================================================================================================================
// Step 9: the base, one rule broken, and a stride.
TRACE(step9)
{
    QueryCopy b;                                                // every field its default: 0, a timestamp pool
    CHECK(b.type == VK_QUERY_TYPE_TIMESTAMP && b.poolQueries == 0u && b.queryCount == 0u && b.bufferSize == 0u && b.flags == 0u);
    b.poolQueries = 4u, b.firstQuery = 0u, b.queryCount = 4u;   // queries 0 to 3 of a pool of 4
    b.bufferSize = 128u, b.bufferUsage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    b.dstOffset = 8u, b.stride = 24u;                           // query i's result starts at 8 + i * 24
    b.flags = VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
    CHECK(QueryResultBytes(b.flags) == 16u && QueryCopyEnd(b) == 96u);
    std::vector<std::string> none = QueryCopyProblems(b);       // none: empty: every rule kept
    CHECK(none.empty());
    b.firstQuery = 1u;                                          // queries 1 to 4: one past the pool's last
    std::vector<std::string> one = QueryCopyProblems(b);        // one: 1 problem, "firstQuery + queryCount, 5, is more than the pool's 4 queries (VUID-vkCmdCopyQueryPoolResults-firstQuery-09437)"
    CHECK(one.size() == 1u && one[0] == "firstQuery + queryCount, 5, is more than the pool's 4 queries (VUID-vkCmdCopyQueryPoolResults-firstQuery-09437)");
    b.firstQuery = 0u, b.flags = VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT, b.stride = 22u;
    std::vector<std::string> stride = QueryCopyProblems(b);     // stride: 1 problem, "dstOffset 8 and stride 22 must be multiples of 4 for 32-bit values (VUID-vkCmdCopyQueryPoolResults-flags-00822)"
    CHECK(stride.size() == 1u && stride[0] == "dstOffset 8 and stride 22 must be multiples of 4 for 32-bit values (VUID-vkCmdCopyQueryPoolResults-flags-00822)");
}

// Step 9's table (each case: exactly one problem, its VUID; the bug that lets it through or names it wrongly) and its
// By-hand answers.
TRACE(byhand_step9)
{
    const std::vector<Broken> cases = BrokenCopies();
    CHECK(cases.size() == 12u);
    for (const Broken& b : cases) CHECK(OneEnding(QueryCopyProblems(b.copy), b.vuid));
    // the table's last column
    auto at = [&](size_t k) { return cases[k].copy; };
    CHECK(BUG(01, QueryCopyProblems, at(7)).empty() && BUG(01, QueryCopyProblems, at(8)).empty());   // 00823: bug 01 lets both through
    CHECK(!BUG(01, QueryCopyProblems, at(5)).empty() && !BUG(01, QueryCopyProblems, at(6)).empty()); // it keeps 00822
    CHECK(BUG(13, QueryCopyProblems, at(6)).empty() && OneEnding(BUG(13, QueryCopyProblems, at(5)), V + "flags-00822"));   // 13: the 32-bit stride only
    CHECK(BUG(03, QueryCopyProblems, at(10)).empty() && BUG(03, QueryCopyProblems, at(9)).empty());   // 03: lets both through (its end is 88)
    CHECK(OneEnding(BUG(05, QueryCopyProblems, at(9)), V + "dstOffset-00819") && OneEnding(BUG(05, QueryCopyProblems, at(10)), V + "dstOffset-00819"));
    CHECK(BUG(07, QueryCopyProblems, at(11)).empty());
    // cases 1 to 6: no planted bug misses them; each of the fifteen gives a problem ending with the case's own VUID
    auto names = [](const std::vector<std::string>& p, const std::string& vuid) {
        for (const std::string& s : p) if (EndsWith(s, "(" + vuid + ")")) return true;
        return false;
    };
    for (size_t k = 0; k < 6; ++k)
    {
        const std::string& v = cases[k].vuid;
        CHECK(names(BUG(01, QueryCopyProblems, at(k)), v) && names(BUG(02, QueryCopyProblems, at(k)), v) && names(BUG(03, QueryCopyProblems, at(k)), v));
        CHECK(names(BUG(04, QueryCopyProblems, at(k)), v) && names(BUG(05, QueryCopyProblems, at(k)), v) && names(BUG(06, QueryCopyProblems, at(k)), v));
        CHECK(names(BUG(07, QueryCopyProblems, at(k)), v) && names(BUG(08, QueryCopyProblems, at(k)), v) && names(BUG(09, QueryCopyProblems, at(k)), v));
        CHECK(names(BUG(10, QueryCopyProblems, at(k)), v) && names(BUG(11, QueryCopyProblems, at(k)), v) && names(BUG(12, QueryCopyProblems, at(k)), v));
        CHECK(names(BUG(13, QueryCopyProblems, at(k)), v) && names(BUG(14, QueryCopyProblems, at(k)), v) && names(BUG(15, QueryCopyProblems, at(k)), v));
    }
    // Q1: firstQuery 4, queryCount 0 breaks 09436 alone: 4 + 0 is not more than 4
    CHECK(4u + 0u <= 4u && OneEnding(QueryCopyProblems(at(0)), V + "firstQuery-09436"));
    // Q2: the correct QueryCopy names flags-00822 for the 32-bit stride, not queryCount-12254: a test wanting 12254 fails on it
    CHECK(OneEnding(QueryCopyProblems(at(6)), V + "flags-00822") && !EndsWith(QueryCopyProblems(at(6))[0], "queryCount-12254)"));
    CHECK(OneEnding(QueryCopyProblems(at(8)), V + "flags-00823"));
    // Q3: bug 04 adds 09437 where firstQuery + queryCount is 4, and refuses the base too
    CHECK(BUG(04, QueryCopyProblems, at(0)).size() == 2u && !BUG(04, QueryCopyProblems, Base()).empty());
    size_t sumFour = 0u, twice = 0u;
    for (const Broken& b : cases)
        if (b.copy.firstQuery + b.copy.queryCount == 4u) { ++sumFour; if (BUG(04, QueryCopyProblems, b.copy).size() == 2u) ++twice; }
    CHECK(sumFour == 9u && twice == 9u);
    // the only bug that gives a second problem for any case is bug 04
    for (const Broken& b : cases)
    {
        CHECK(BUG(01, QueryCopyProblems, b.copy).size() <= 1u && BUG(02, QueryCopyProblems, b.copy).size() <= 1u);
        CHECK(BUG(03, QueryCopyProblems, b.copy).size() <= 1u && BUG(05, QueryCopyProblems, b.copy).size() <= 1u);
        CHECK(BUG(06, QueryCopyProblems, b.copy).size() <= 1u && BUG(07, QueryCopyProblems, b.copy).size() <= 1u);
        CHECK(BUG(10, QueryCopyProblems, b.copy).size() <= 1u && BUG(11, QueryCopyProblems, b.copy).size() <= 1u);
        CHECK(BUG(12, QueryCopyProblems, b.copy).size() <= 1u && BUG(13, QueryCopyProblems, b.copy).size() <= 1u);
    }
    // the base: only bug 04 refuses it
    CHECK(BUG(01, QueryCopyProblems, Base()).empty() && BUG(02, QueryCopyProblems, Base()).empty() && BUG(03, QueryCopyProblems, Base()).empty());
    CHECK(BUG(05, QueryCopyProblems, Base()).empty() && BUG(06, QueryCopyProblems, Base()).empty() && BUG(07, QueryCopyProblems, Base()).empty());
    CHECK(BUG(10, QueryCopyProblems, Base()).empty() && BUG(11, QueryCopyProblems, Base()).empty() && BUG(12, QueryCopyProblems, Base()).empty());
    CHECK(BUG(13, QueryCopyProblems, Base()).empty());
}

// =====================================================================================================================
// Step 10: one result's bytes, the end, an exact fit and one byte short, no queries.
TRACE(step10)
{
    QueryCopy b = Base();                                       // Step 9's base: 4 queries from byte 8, stride 24, 64-bit with availability
    VkDeviceSize one = QueryResultBytes(b.flags);               // one: 16: a value and its availability, 8 bytes each
    CHECK(one == 16u);
    VkDeviceSize end = QueryCopyEnd(b);                         // end: 96, which is 8 + 3 * 24 + 16
    CHECK(end == 96u);
    b.bufferSize = 96u;
    std::vector<std::string> fits = QueryCopyProblems(b);       // fits: empty: 96 bytes hold the results exactly
    CHECK(fits.empty());
    b.bufferSize = 95u;
    std::vector<std::string> tight = QueryCopyProblems(b);      // tight: 1 problem, "the results end at byte 96, past the buffer's 95 (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)"
    CHECK(tight.size() == 1u && tight[0] == "the results end at byte 96, past the buffer's 95 (VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)");
    b.queryCount = 0u;
    VkDeviceSize nothing = QueryCopyEnd(b);                     // nothing: 8: with no queries, the end is dstOffset
    CHECK(nothing == 8u && QueryCopyProblems(b).empty());
}

// Step 10's tables and By-hand answers.
TRACE(byhand_step10)
{
    struct Edge { QueryCopy c; VkDeviceSize end; };
    auto edge = [](void (*change)(QueryCopy&), VkDeviceSize end) { return Edge{With(change), end}; };
    const Edge edges[8] = {
        edge([](QueryCopy&) {}, 96u),
        edge([](QueryCopy& c) { c.bufferSize = 96u; }, 96u),
        edge([](QueryCopy& c) { c.firstQuery = 2u, c.queryCount = 2u; }, 48u),
        edge([](QueryCopy& c) { c.firstQuery = 3u, c.queryCount = 1u, c.stride = 0u; }, 24u),
        edge([](QueryCopy& c) { c.queryCount = 1u, c.stride = 0u, c.bufferSize = 24u; }, 24u),
        edge([](QueryCopy& c) { c.flags = k32, c.dstOffset = 4u, c.stride = 12u, c.bufferSize = 48u; }, 48u),
        edge([](QueryCopy& c) { c.queryCount = 0u, c.dstOffset = 120u; }, 120u),
        edge([](QueryCopy& c) { c.type = VK_QUERY_TYPE_OCCLUSION, c.flags |= VK_QUERY_RESULT_PARTIAL_BIT; }, 96u),
    };
    for (const Edge& e : edges) CHECK(QueryCopyProblems(e.c).empty() && QueryCopyEnd(e.c) == e.end);
    CHECK(8u + 1u * 24u + 16u == 48u && 8u + 0u * 0u + 16u == 24u);
    // the table's bug column
    CHECK(BUG(02, QueryCopyEnd, edges[0].c) == 104u);                                    // bug 02: 104 for the base
    CHECK(!BUG(02, QueryCopyProblems, edges[1].c).empty());                              // refuses 96 bytes
    CHECK(!BUG(04, QueryCopyProblems, edges[2].c).empty());                              // refuses the pool's last query
    CHECK(!BUG(06, QueryCopyProblems, edges[3].c).empty() && !BUG(06, QueryCopyProblems, edges[4].c).empty());
    CHECK(BUG(02, QueryCopyEnd, edges[4].c) == 8u);
    CHECK(!BUG(02, QueryCopyProblems, edges[5].c).empty());                              // refuses the 32-bit exact fit
    CHECK(!BUG(12, QueryCopyProblems, edges[7].c).empty());                              // PARTIAL on an occlusion pool
    for (int k = 0; k < 7; ++k) CHECK(BUG(12, QueryCopyProblems, edges[k].c).empty());    // and only there
    // no planted bug is wrong on the edge "queryCount 0, dstOffset 120"
    {
        const QueryCopy& c = edges[6].c;
        CHECK(BUG(01, QueryCopyProblems, c).empty() && BUG(02, QueryCopyProblems, c).empty() && BUG(03, QueryCopyProblems, c).empty());
        CHECK(BUG(04, QueryCopyProblems, c).empty() && BUG(05, QueryCopyProblems, c).empty() && BUG(06, QueryCopyProblems, c).empty());
        CHECK(BUG(07, QueryCopyProblems, c).empty() && BUG(10, QueryCopyProblems, c).empty() && BUG(11, QueryCopyProblems, c).empty());
        CHECK(BUG(12, QueryCopyProblems, c).empty() && BUG(13, QueryCopyProblems, c).empty());
        CHECK(BUG(01, QueryCopyEnd, c) == 120u && BUG(02, QueryCopyEnd, c) == 120u && BUG(10, QueryCopyEnd, c) == 120u && BUG(11, QueryCopyEnd, c) == 120u);
    }
    // QueryResultBytes for four sets of flags; bug 11 counts availability always
    CHECK(QueryResultBytes(k64) == 16u && QueryResultBytes(k32) == 8u && QueryResultBytes(VK_QUERY_RESULT_64_BIT) == 8u && QueryResultBytes(0u) == 4u);
    CHECK(Bug11::QueryResultBytes(VK_QUERY_RESULT_64_BIT) == 16u && Bug11::QueryResultBytes(0u) == 8u);
    CHECK(Bug11::QueryResultBytes(k64) == 16u && Bug11::QueryResultBytes(k32) == 8u);
    // the three that do not fit
    QueryCopy shortOne = Base(); shortOne.bufferSize = 95u;
    QueryCopy shortZero = Base(); shortZero.queryCount = 1u, shortZero.stride = 0u, shortZero.bufferSize = 23u;
    QueryCopy huge = Base(); huge.stride = ~VkDeviceSize(7);
    for (const QueryCopy* c : {&shortOne, &shortZero, &huge}) CHECK(OneEnding(QueryCopyProblems(*c), V + "dstBuffer-00824"));
    CHECK(QueryCopyEnd(huge) == ~VkDeviceSize(0) && QueryCopyEnd(huge) == 18446744073709551615ull);
    CHECK(VkDeviceSize(8u + 3u * huge.stride + 16u) == 0u && huge.stride == 18446744073709551608ull && huge.stride % 8u == 0u);
    CHECK(BUG(02, QueryCopyProblems, shortZero).empty());                                // bug 02 lets the 23 through (its end is 8)
    CHECK(BUG(10, QueryCopyEnd, huge) == 0u && BUG(10, QueryCopyProblems, huge).empty()); // bug 10 wraps round to 0
    // the 95 bytes: bug 03 lets them through (its end is 88), bug 05 names 00819
    CHECK(BUG(03, QueryCopyProblems, shortOne).empty() && BUG(03, QueryCopyEnd, shortOne) == 88u);
    CHECK(OneEnding(BUG(05, QueryCopyProblems, shortOne), V + "dstOffset-00819"));
    // the 32-bit edge: dstOffset 4 and stride 12 not multiples of 8; of the fifteen bugs only 02 refuses it, for its
    // end, and 04, which refuses every copy that reaches the pool's last query, the base too
    {
        const QueryCopy& c = edges[5].c;
        CHECK(c.dstOffset % 8u != 0u && c.stride % 8u != 0u);
        CHECK(OneEnding(BUG(02, QueryCopyProblems, c), V + "dstBuffer-00824"));
        CHECK(OneEnding(BUG(04, QueryCopyProblems, c), V + "firstQuery-09437"));
        CHECK(BUG(01, QueryCopyProblems, c).empty() && BUG(03, QueryCopyProblems, c).empty());
        CHECK(BUG(05, QueryCopyProblems, c).empty() && BUG(06, QueryCopyProblems, c).empty() && BUG(07, QueryCopyProblems, c).empty());
        CHECK(BUG(08, QueryCopyProblems, c).empty() && BUG(09, QueryCopyProblems, c).empty() && BUG(10, QueryCopyProblems, c).empty());
        CHECK(BUG(11, QueryCopyProblems, c).empty() && BUG(12, QueryCopyProblems, c).empty() && BUG(13, QueryCopyProblems, c).empty());
        CHECK(BUG(14, QueryCopyProblems, c).empty() && BUG(15, QueryCopyProblems, c).empty());
    }
    // Step 1: QueryCopy checks a stride's alignment even for one query ...
    {
        QueryCopy lone = Base();
        lone.flags = k32, lone.queryCount = 1u, lone.stride = 22u;
        CHECK(OneEnding(QueryCopyProblems(lone), V + "flags-00822"));
    }
    // ... and no copy of the lesson has one query and a stride out of line: the edges, the three that do not fit, Step 9's
    // cases and Step 12's three copies (queries 4, 4 and 2)
    {
        std::vector<QueryCopy> all = {shortOne, shortZero, huge};
        for (const Edge& e : edges) all.push_back(e.c);
        for (const Broken& b : BrokenCopies()) all.push_back(b.copy);
        QueryCopy narrow12 = Base();
        narrow12.flags = k32, narrow12.dstOffset = 4u, narrow12.stride = 12u, narrow12.bufferSize = 64u;
        QueryCopy middle12 = Base();
        middle12.firstQuery = 1u, middle12.queryCount = 2u;
        all.push_back(Base()), all.push_back(narrow12), all.push_back(middle12);
        size_t lone = 0u;
        for (const QueryCopy& c : all)
            if (c.queryCount == 1u) { ++lone; CHECK(c.stride % ((c.flags & VK_QUERY_RESULT_64_BIT) ? 8u : 4u) == 0u); }
        CHECK(all.size() == 26u && lone == 3u);
    }
    // bug 11 refuses nothing the edges hold (each asks for availability): only QueryResultBytes shows it
    for (const Edge& e : edges) CHECK(BUG(11, QueryCopyProblems, e.c).empty() && BUG(11, QueryCopyEnd, e.c) == e.end);
}

// =====================================================================================================================
// Step 11: one broken case, refused, then recorded directly, with the layer.
TRACE(step11)
{
    auto kit = FRG::Test::MakeKit();                            //~
    const VkQueryPool pool = MakePool(kit->gpu.device.Handle()); //~
    const VkCommandBuffer cmd = Begin(*kit);                    //~
    QueryCopy b = Base();
    b.flags = k32, b.stride = 22u;                              // b: 32-bit values, stride 22: flags-00822, by QueryCopy
    CHECK(OneEnding(QueryCopyProblems(b), V + "flags-00822"));
    Buffer buffer = FRG::Test::MakeBuffer(*kit, b.bufferSize, b.bufferUsage, MemoryUsage::DeviceLocal);   // a real buffer of 128 bytes, for TRANSFER_DST
    CHECK(buffer.Handle() != VK_NULL_HANDLE && b.bufferSize == 128u);
    FRG::Test::ValidationWatch refused;
    Result<void> recorded = RecordQueryCopy(cmd, pool, buffer.Handle(), b);   // recorded: an error, InvalidArgument; refused.New(): 0
    CHECK(!recorded && recorded.GetError().Code() == ErrorCode::InvalidArgument && refused.New() == 0u);
    FRG::Test::ValidationWatch direct;
    vkCmdCopyQueryPoolResults(cmd, pool, b.firstQuery, b.queryCount, buffer.Handle(), b.dstOffset, b.stride, b.flags);   // direct.New(): 1
    CHECK(direct.New() == 1u);
    std::string said = LastValidationErrorOnThisThread();       // said ends "queries.html#VUID-vkCmdCopyQueryPoolResults-queryCount-12254)"
    CHECK(EndsWith(said, "queries.html#VUID-vkCmdCopyQueryPoolResults-queryCount-12254)"));
    CHECK(said.find("#VUID-vkCmdCopyQueryPoolResults-flags-00822)") == std::string::npos);
    EndAndFree(*kit, cmd);                                      //~
    vkDestroyQueryPool(kit->gpu.device.Handle(), pool, nullptr); //~
}

// Step 11's table: what the layer names for each case; and bugs 08, 05, 01, 13 asked the same way.
TRACE(byhand_step11)
{
    auto kit = FRG::Test::MakeKit();
    const VkQueryPool pool = MakePool(kit->gpu.device.Handle());
    auto correct = [](VkCommandBuffer cb, VkQueryPool p, VkBuffer b, const QueryCopy& c) { return RecordQueryCopy(cb, p, b, c); };
    const std::vector<Broken> cases = BrokenCopies();
    for (size_t k = 0; k < cases.size(); ++k)
    {
        const Asked a = Ask(*kit, pool, cases[k].copy, correct);
        std::string want = cases[k].vuid;
        if (k == 6) want = V + "queryCount-12254";
        if (k == 8) want = V + "queryCount-12255";
        CHECK(!a.recorded && a.whileRefused == 0u && a.direct == 1u && EndsWith(a.said, "#" + want + ")"));
        if (k != 6 && k != 8) CHECK(a.said.find("#" + cases[k].vuid + ")") != std::string::npos);
    }
    // bug 08 records the copy before it checks it: the first watch sees 1 error, the copy it recorded
    auto bug08 = [](VkCommandBuffer cb, VkQueryPool p, VkBuffer b, const QueryCopy& c) { return BUGREC(08, cb, p, b, c); };
    for (const Broken& b : cases)
    {
        const Asked a = Ask(*kit, pool, b.copy, bug08);
        CHECK(!a.recorded && a.whileRefused == 1u);
    }
    // the exact fit of 96 bytes: QueryCopy allows it, the layer reports 00824 for it
    {
        QueryCopy fit = Base();
        fit.bufferSize = 96u;
        const Asked a = Ask(*kit, pool, fit, correct);
        CHECK(a.recorded && a.whileRefused == 1u);   // recorded by the correct code, and reported by the layer
        CHECK(EndsWith(a.said, "#" + V + "dstBuffer-00824)"));
    }
    vkDestroyQueryPool(kit->gpu.device.Handle(), pool, nullptr);
}

// =====================================================================================================================
// Step 12: the base copied, run, read.
TRACE(step12)
{
    auto kit = FRG::Test::MakeKit();                            //~
    const VkQueryPool pool = MakePool(kit->gpu.device.Handle()); //~
    const FRG::Test::ValidationWatch watch;                     //~
    QueryCopy b = Base();                                       // 4 queries from byte 8, stride 24, 64-bit with availability
    Buffer buffer = FRG::Test::MakeBuffer(*kit, b.bufferSize, b.bufferUsage, MemoryUsage::HostVisible);
    std::memset(buffer.MappedData(), 0xAB, size_t(b.bufferSize));   // all 128 bytes 0xAB
    CHECK(static_cast<const unsigned char*>(buffer.MappedData())[127] == 0xABu);
    bool ok = false;                                            //~
    FRG::Test::Run(*kit, [&](VkCommandBuffer cmd) {
        vkCmdResetQueryPool(cmd, pool, 0u, b.poolQueries);
        for (uint32_t q = 0u; q < b.poolQueries; ++q)
            vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, pool, q);
        Result<void> recorded = RecordQueryCopy(cmd, pool, buffer.Handle(), b);   // recorded: a success
        ok = static_cast<bool>(recorded);                       //~
        RecordHostReadBarrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT); //~
    });                                                         // submitted, and waited for
    CHECK(ok);
    uint64_t stamps[4] = {};                                    //~
    vkGetQueryPoolResults(kit->gpu.device.Handle(), pool, 0u, 4u, sizeof(stamps), stamps, sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT); //~
    const unsigned char* bytes = static_cast<const unsigned char*>(buffer.MappedData());
    uint64_t value = 0u;
    std::memcpy(&value, bytes + 8, 8u);                         // value: query 0's timestamp, as vkGetQueryPoolResults reads it
    CHECK(value == stamps[0] && value != 0u);
    uint64_t available = 0u;
    std::memcpy(&available, bytes + 16, 8u);                    // available: 1 on this GPU
    CHECK(available == 1u);
    unsigned char gap = bytes[24];                              // gap: 0xAB: bytes 24 to 31 are as they were
    CHECK(gap == 0xABu);
    CHECK(watch.New() == 0u);
    vkDestroyQueryPool(kit->gpu.device.Handle(), pool, nullptr); //~
}

// Step 12's table and By-hand answers: the three copies, run with the correct code and with bugs 09, 14 and 15.
TRACE(byhand_step12)
{
    auto kit = FRG::Test::MakeKit();
    const VkQueryPool pool = MakePool(kit->gpu.device.Handle());
    auto correct = [](VkCommandBuffer cb, VkQueryPool p, VkBuffer b, const QueryCopy& c) { return RecordQueryCopy(cb, p, b, c); };
    auto bug09 = [](VkCommandBuffer cb, VkQueryPool p, VkBuffer b, const QueryCopy& c) { return BUGREC(09, cb, p, b, c); };
    auto bug14 = [](VkCommandBuffer cb, VkQueryPool p, VkBuffer b, const QueryCopy& c) { return BUGREC(14, cb, p, b, c); };
    auto bug15 = [](VkCommandBuffer cb, VkQueryPool p, VkBuffer b, const QueryCopy& c) { return BUGREC(15, cb, p, b, c); };
    QueryCopy wide = Base();
    QueryCopy narrow = Base();
    narrow.flags = k32, narrow.dstOffset = 4u, narrow.stride = 12u, narrow.bufferSize = 64u;
    QueryCopy middle = Base();
    middle.firstQuery = 1u, middle.queryCount = 2u;
    // the correct code: all three right, no validation error; the four stamps differ; the 32-bit values the low 32 bits
    for (const QueryCopy* c : {&wide, &narrow, &middle})
    {
        const Ran r = RunCopy(*kit, pool, *c, correct);
        CHECK(r.recorded && Right(r, *c) && r.errors == 0u);
        bool apart = true;
        for (int q = 1; q < 4; ++q) for (int p = 0; p < q; ++p) if (r.stamps[q] == r.stamps[p]) apart = false;
        CHECK(apart);
        CHECK(r.stamps[0] > 0xFFFFFFFFull);   // over 32 bits here, so the 32-bit copy wraps
    }
    {
        const Ran r = RunCopy(*kit, pool, narrow, correct);
        // By hand: query 2's value at bytes 28 to 31, its availability at 32 to 35
        CHECK(Read(r, 28u, 4u) == (r.stamps[2] & 0xFFFFFFFFu) && Read(r, 32u, 4u) == 1u && r.bytes[27] == 0xABu && r.bytes[36] == 0xABu);
        CHECK(4u + 2u * 12u == 28u);
    }
    {
        // the first run's byte layout for the middle copy: query 1 at byte 8
        const Ran r = RunCopy(*kit, pool, middle, correct);
        CHECK(Read(r, 8u, 8u) == r.stamps[1] && Read(r, 32u, 8u) == r.stamps[2] && r.bytes[56] == 0xABu);
    }
    // bug 09: 32-bit results in a 64-bit copy: the 8 bytes read as query 0's value are not it, in both 64-bit copies
    for (const QueryCopy* c : {&wide, &middle})
    {
        const Ran r = RunCopy(*kit, pool, *c, bug09);
        CHECK(r.recorded && !Right(r, *c));
        for (uint32_t i = 0u; i < c->queryCount; ++i) CHECK(Read(r, size_t(c->dstOffset + i * c->stride), 8u) != r.stamps[c->firstQuery + i]);
        CHECK(Read(r, 8u, 4u) == (r.stamps[c->firstQuery] & 0xFFFFFFFFu) && Read(r, 12u, 4u) == 1u);   // the low 32 bits, then the availability above them
    }
    {
        const Ran r = RunCopy(*kit, pool, narrow, bug09);
        CHECK(Right(r, narrow));   // a 32-bit copy is right on bug 09
    }
    // bugs 14 and 15 write the same bytes as the correct code for the first two copies; only the third shows them
    for (const QueryCopy* c : {&wide, &narrow})
    {
        CHECK(Right(RunCopy(*kit, pool, *c, bug14), *c));
        CHECK(Right(RunCopy(*kit, pool, *c, bug15), *c));
    }
    {
        const Ran r14 = RunCopy(*kit, pool, middle, bug14);
        CHECK(!Right(r14, middle) && Read(r14, 8u, 8u) == r14.stamps[0]);   // query 0's value where query 1's must be
        const Ran r15 = RunCopy(*kit, pool, middle, bug15);
        CHECK(!Right(r15, middle) && r15.bytes[56] != 0xABu && Read(r15, 56u, 8u) == r15.stamps[3]);   // a third result at byte 56
        CHECK(8u + 2u * 24u == 56u);
    }
    vkDestroyQueryPool(kit->gpu.device.Handle(), pool, nullptr);
}

