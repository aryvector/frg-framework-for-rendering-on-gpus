// Lesson 113, Step 6's narrow tests: only a refusal checked, for each broken case; no edge, no layer, no run.
// Lesson 113: your tests of QueryCopy (subject/QueryCopy.hpp). Write each body; keep each title as it is: the judge's
// report and the lesson's page name the tests by them. As shipped, every test checks nothing, so each passes and proves nothing:
// run ./JudgeTests.sh 113 (JudgeTests.bat 113 on Windows) to see what that misses.
#include "GpuKit.hpp"
#include "QueryCopy.hpp"
#include "TestSupport.hpp"
#include <Resources/Image.hpp>
#include <Profiling/Timestamps.hpp>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Profiling;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L113")
{

namespace
{
constexpr VkQueryResultFlags k64 = VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
constexpr VkQueryResultFlags k32 = VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;

/// The copy every case starts from: 4 timestamp queries into a buffer of 128 bytes, 64-bit values with availability,
/// offset 8, stride 24. It keeps every rule; its last value ends at byte 96.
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

/// One rule broken, and only that one: the case's name, the copy, and the VUID it must be reported with.
struct Broken
{
    std::string name;   // not const char*: doctest writes that as a pointer (here: 1)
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

/// The problems, one a line, for a failure message.
std::string Lines(const std::vector<std::string>& problems)
{
    std::string all;
    for (const std::string& p : problems) all += "\n    " + p;
    return problems.empty() ? std::string(" none") : all;
}
} // namespace

FRG_TEST("Each rule broken alone is reported once, with its own VUID",
         "A check is only as good as its rules: one left out, or reported with the wrong VUID, is found only by a case "
         "that breaks that rule and no other, so that nothing else can be what was reported.",
         "A copy that keeps every rule, and gives no problem. Then, for each rule, the same copy with that rule alone "
         "broken: exactly one problem, ending with that rule's VUID in parentheses.")
{
    CHECK(QueryCopyProblems(Base()).empty());
    for (const Broken& b : BrokenCopies())
        CHECK_MESSAGE(!QueryCopyProblems(b.copy).empty(), b.name << ": refused");   // refused, for any reason
}

FRG_TEST("At each rule's edge the copy is allowed, and ends where the specification puts it",
         "A check that refuses too much is as wrong as one that refuses too little, and only a case at the edge of a rule "
         "tells the two apart: the last query of the pool, a buffer that holds the results exactly, a stride of 0 for one "
         "query.",
         "Copies on the allowed side of each edge give no problem, and QueryCopyEnd is the specification's arithmetic: "
         "dstOffset + (queryCount - 1) * stride + one result. One byte short is 00824; a stride too large to add up is "
         "not wrapped round.")
{
    // your test
}

FRG_TEST("A broken copy is refused and records nothing; recorded anyway, the layer names the same rule",
         "The VUIDs in a check are written by hand from the specification; the validation layer is a second reading of "
         "the same rules. Where both say the same, the check names the rule the layer would; and a copy the check "
         "refuses must not reach the command buffer at all.",
         "With the layer, a real pool of 4 timestamps and, for each broken case, a real buffer of its size and usage. "
         "RecordQueryCopy refuses it and the layer says nothing; vkCmdCopyQueryPoolResults of the same copy, recorded "
         "and never submitted, gives one validation error, naming the rule QueryCopyProblems named (for a stride, layer "
         "1.4.357 names its own queryCount-12254 or 12255).")
{
    // your test
}

FRG_TEST("A copy run writes each query's value and availability where the specification says, and nothing else",
         "The check can be right and the recording wrong: what reaches the GPU is the first query, the count, the flags, "
         "the offset and the stride the command is given. Only a run, read back byte by byte, shows where the results "
         "went.",
         "4 timestamps written, then copied by RecordQueryCopy into a buffer of 0xAB bytes: 64-bit with availability at "
         "offset 8, stride 24, in 128 bytes; 32-bit at offset 4, stride 12, in 64; queries 1 and 2 alone, 64-bit. Each "
         "value the one vkGetQueryPoolResults reads for that query (32-bit: its low 32 bits, or all ones), its "
         "availability not 0, every other byte still 0xAB.")
{
    // your test
}

} // TEST_SUITE
