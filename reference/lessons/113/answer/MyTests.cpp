// Lesson 113: your tests of QueryCopy (subject/QueryCopy.hpp). Write each body; keep each title as it is: the judge's
// report and the lesson's page name the tests by them. As shipped, every test checks nothing, so each passes and proves nothing:
// run JudgeTests.bat 113 to see what that misses.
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

//@@ step 9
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
    std::string name;   // not const char*: doctest printed one first in a message as 1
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
    CHECK_MESSAGE(QueryCopyProblems(Base()).empty(), "the copy every case starts from:" << Lines(QueryCopyProblems(Base())));
    for (const Broken& b : BrokenCopies())
    {
        const std::vector<std::string> problems = QueryCopyProblems(b.copy);
        const std::string ending = std::string("(") + b.vuid + ")";
        const bool one = problems.size() == 1u && problems[0].ends_with(ending);
        CHECK_MESSAGE(one, b.name << ": want only " << b.vuid << ", got" << Lines(problems));
    }
}
//@@ end

//@@ step 10
FRG_TEST("At each rule's edge the copy is allowed, and ends where the specification puts it",
         "A check that refuses too much is as wrong as one that refuses too little, and only a case at the edge of a rule "
         "tells the two apart: the last query of the pool, a buffer that holds the results exactly, a stride of 0 for one "
         "query.",
         "Copies on the allowed side of each edge give no problem, and QueryCopyEnd is the specification's arithmetic: "
         "dstOffset + (queryCount - 1) * stride + one result. One byte short is 00824; a stride too large to add up is "
         "not wrapped round.")
{
    struct Edge
    {
        std::string name;
        QueryCopy copy;
        VkDeviceSize end;
    };
    std::vector<Edge> edges;
    auto add = [&](const char* name, VkDeviceSize end, auto change) {
        QueryCopy c = Base();
        change(c);
        edges.push_back({name, c, end});
    };
    add("the copy every case starts from", 96u, [](QueryCopy&) {});
    add("a buffer of 96 bytes, exactly the results", 96u, [](QueryCopy& c) { c.bufferSize = 96u; });
    add("firstQuery 2, queryCount 2: up to the pool's last query", 48u, [](QueryCopy& c) { c.firstQuery = 2u, c.queryCount = 2u; });
    add("firstQuery 3, queryCount 1, stride 0", 24u,
        [](QueryCopy& c) { c.firstQuery = 3u, c.queryCount = 1u, c.stride = 0u; });
    add("one query, stride 0, a buffer of 24 bytes", 24u,
        [](QueryCopy& c) { c.queryCount = 1u, c.stride = 0u, c.bufferSize = 24u; });
    add("32-bit values, dstOffset 4, stride 12, a buffer of 48 bytes", 48u,
        [](QueryCopy& c) { c.flags = k32, c.dstOffset = 4u, c.stride = 12u, c.bufferSize = 48u; });
    add("queryCount 0, dstOffset 120", 120u, [](QueryCopy& c) { c.queryCount = 0u, c.dstOffset = 120u; });
    add("PARTIAL on an occlusion pool", 96u,
        [](QueryCopy& c) { c.type = VK_QUERY_TYPE_OCCLUSION, c.flags |= VK_QUERY_RESULT_PARTIAL_BIT; });
    for (const Edge& e : edges)
    {
        CHECK_MESSAGE(QueryCopyProblems(e.copy).empty(), e.name << ": want no problem, got" << Lines(QueryCopyProblems(e.copy)));
        CHECK_MESSAGE(QueryCopyEnd(e.copy) == e.end, e.name << ": the results end at " << QueryCopyEnd(e.copy) << ", want " << e.end);
    }
    CHECK(QueryResultBytes(k64) == 16u);
    CHECK(QueryResultBytes(k32) == 8u);
    CHECK(QueryResultBytes(VK_QUERY_RESULT_64_BIT) == 8u);
    CHECK(QueryResultBytes(0u) == 4u);
    // one byte short of each exact fit: the storage rule, and only it
    QueryCopy shortOne = Base();
    shortOne.bufferSize = 95u;
    QueryCopy shortZero = Base();
    shortZero.queryCount = 1u, shortZero.stride = 0u, shortZero.bufferSize = 23u;
    QueryCopy huge = Base();
    huge.stride = ~VkDeviceSize(7);   // 2^64 - 8, a multiple of 8: 8 + 3 * stride + 16 is 3 * 2^64, which wraps round to 0
    for (const QueryCopy* c : {&shortOne, &shortZero, &huge})
    {
        const std::vector<std::string> problems = QueryCopyProblems(*c);
        const bool one = problems.size() == 1u && problems[0].ends_with("(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)");
        CHECK_MESSAGE(one, "a buffer the results do not fit (end " << QueryCopyEnd(*c) << ", size " << c->bufferSize
                                                                   << "): want only 00824, got" << Lines(problems));
    }
    CHECK(QueryCopyEnd(huge) == ~VkDeviceSize(0));
}
//@@ end

//@@ step 11
FRG_TEST("A broken copy is refused and records nothing; recorded anyway, the layer names the same rule",
         "The VUIDs in a check are written by hand from the specification; the validation layer is a second reading of "
         "the same rules. Where both say the same, the check names the rule the layer would; and a copy the check "
         "refuses must not reach the command buffer at all.",
         "With the layer, a real pool of 4 timestamps and, for each broken case, a real buffer of its size and usage. "
         "RecordQueryCopy refuses it and the layer says nothing; vkCmdCopyQueryPoolResults of the same copy, recorded "
         "and never submitted, gives one validation error, naming the rule QueryCopyProblems named (for a stride, layer "
         "1.4.357 names its own queryCount-12254 or 12255).")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing to compare with");
    auto kit = FRG::Test::MakeKit();
    const VkDevice d = kit->gpu.device.Handle();
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qi.queryCount = 4u;
    VkQueryPool pool = VK_NULL_HANDLE;
    REQUIRE(vkCreateQueryPool(d, &qi, nullptr, &pool) == VK_SUCCESS);
    for (const Broken& b : BrokenCopies())
    {
        Buffer buffer = FRG::Test::MakeBuffer(*kit, b.copy.bufferSize, b.copy.bufferUsage, MemoryUsage::DeviceLocal);
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = kit->pool->Handle();
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = 1u;
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        REQUIRE(vkAllocateCommandBuffers(d, &ai, &cmd) == VK_SUCCESS);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(cmd, &bi) == VK_SUCCESS);
        const FRG::Test::ValidationWatch refused;
        const Result<void> recorded = RecordQueryCopy(cmd, pool, buffer.Handle(), b.copy);
        CHECK_MESSAGE(!recorded, b.name << ": RecordQueryCopy recorded a copy that breaks " << b.vuid);
        CHECK_MESSAGE(refused.New() == 0u, b.name << ": the layer reported what RecordQueryCopy did: "
                                                  << LastValidationErrorOnThisThread());
        const std::vector<std::string> problems = QueryCopyProblems(b.copy);
        const FRG::Test::ValidationWatch direct;
        // Broken on purpose. The layer reports it and, with the tests' messenger, stops the call there: no driver is
        // handed it, and nothing is submitted.
        vkCmdCopyQueryPoolResults(cmd, pool, b.copy.firstQuery, b.copy.queryCount, buffer.Handle(), b.copy.dstOffset,
                                  b.copy.stride, b.copy.flags);
        REQUIRE(vkEndCommandBuffer(cmd) == VK_SUCCESS);
        vkFreeCommandBuffers(d, kit->pool->Handle(), 1u, &cmd);
        const std::string said = LastValidationErrorOnThisThread();
        CHECK_MESSAGE(direct.New() == 1u, b.name << ": the layer reported " << direct.New() << " errors");
        const size_t open = problems.empty() ? std::string::npos : problems[0].rfind("(VUID-");
        const std::string named = open == std::string::npos ? "nothing" : problems[0].substr(open + 1u, problems[0].size() - open - 2u);
        // The end of the link to the rule. A stride's rule has a VUID of its own by the specification of 1.4.357, where
        // 00822 and 00823 keep only dstOffset: layer 1.4.357 names that one for a stride QueryCopy calls 00822 or 00823.
        const std::string split = named == "VUID-vkCmdCopyQueryPoolResults-flags-00822"   ? "VUID-vkCmdCopyQueryPoolResults-queryCount-12254"
                                  : named == "VUID-vkCmdCopyQueryPoolResults-flags-00823" ? "VUID-vkCmdCopyQueryPoolResults-queryCount-12255"
                                                                                          : named;
        CHECK_MESSAGE((said.find("#" + named + ")") != std::string::npos || said.find("#" + split + ")") != std::string::npos),
                      b.name << ": QueryCopy named " << named << "; the layer said: " << said);
    }
    vkDestroyQueryPool(d, pool, nullptr);
}
//@@ end

//@@ step 12
FRG_TEST("A copy run writes each query's value and availability where the specification says, and nothing else",
         "The check can be right and the recording wrong: what reaches the GPU is the first query, the count, the flags, "
         "the offset and the stride the command is given. Only a run, read back byte by byte, shows where the results "
         "went.",
         "4 timestamps written, then copied by RecordQueryCopy into a buffer of 0xAB bytes: 64-bit with availability at "
         "offset 8, stride 24, in 128 bytes; 32-bit at offset 4, stride 12, in 64; queries 1 and 2 alone, 64-bit. Each "
         "value the one vkGetQueryPoolResults reads for that query (32-bit: its low 32 bits, or all ones), its "
         "availability not 0, every other byte still 0xAB.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const VkDevice d = kit->gpu.device.Handle();
        const Result<TimestampProperties> clock =
            QueryTimestampProperties(kit->gpu.device.PhysicalHandle(), kit->gpu.device.GraphicsQueue().FamilyIndex());
        FRG_REQUIRE_GPU_SUPPORT(clock.HasValue(), "the graphics queue writes no timestamps");
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qi.queryCount = 4u;
        VkQueryPool pool = VK_NULL_HANDLE;
        REQUIRE(vkCreateQueryPool(d, &qi, nullptr, &pool) == VK_SUCCESS);
        QueryCopy wide = Base();
        QueryCopy narrow = Base();
        narrow.flags = k32, narrow.dstOffset = 4u, narrow.stride = 12u, narrow.bufferSize = 64u;
        QueryCopy middle = Base();
        middle.firstQuery = 1u, middle.queryCount = 2u;
        for (const QueryCopy* c : {&wide, &narrow, &middle})
        {
            Buffer buffer = FRG::Test::MakeBuffer(*kit, c->bufferSize, c->bufferUsage, MemoryUsage::HostVisible);
            std::memset(buffer.MappedData(), 0xAB, size_t(c->bufferSize));
            REQUIRE(buffer.Flush());   // in memory that is not coherent, the GPU sees the bytes only after a flush (Lesson 16)
            FRG::Test::Run(*kit, [&](VkCommandBuffer cmd) {
                vkCmdResetQueryPool(cmd, pool, 0u, 4u);
                for (uint32_t q = 0u; q < 4u; ++q) vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, pool, q);
                const Result<void> recorded = RecordQueryCopy(cmd, pool, buffer.Handle(), *c);
                REQUIRE_MESSAGE(recorded, (recorded ? "" : recorded.GetError().Detail()));
                RecordHostReadBarrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            });
            REQUIRE(buffer.Invalidate());   // and the CPU sees the GPU's writes only after an invalidate (Lesson 16)
            uint64_t stamps[4] = {};   // the same four queries, read the CPU's way
            REQUIRE(vkGetQueryPoolResults(d, pool, 0u, 4u, sizeof(stamps), stamps, sizeof(uint64_t),
                                          VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) == VK_SUCCESS);
            // No rule says two timestamps differ, so equal ones are a warning, not a failure: a copy from the wrong
            // query then looks like the right one, and this run cannot show it.
            bool apart = true;
            for (uint32_t q = 1u; q < 4u; ++q)
                for (uint32_t p = 0u; p < q; ++p)
                    if (stamps[q] == stamps[p]) apart = false;
            WARN_MESSAGE(apart, "two of the four timestamps are equal: a copy from the wrong query would not show in this run");
            const VkDeviceSize w = (c->flags & VK_QUERY_RESULT_64_BIT) ? 8u : 4u;
            const auto* bytes = static_cast<const unsigned char*>(buffer.MappedData());
            std::vector<bool> written(size_t(c->bufferSize), false);
            for (uint32_t i = 0u; i < c->queryCount; ++i)
            {
                const uint32_t q = c->firstQuery + i;
                const VkDeviceSize at = c->dstOffset + i * c->stride;
                uint64_t value = 0u, available = 0u;
                std::memcpy(&value, bytes + at, size_t(w));
                std::memcpy(&available, bytes + at + w, size_t(w));
                // in 32 bits, a value too big for them may wrap round (its low 32 bits) or saturate (all ones)
                const uint64_t want = w == 8u ? stamps[q] : stamps[q] & 0xFFFFFFFFu;
                const bool saturated = w == 4u && stamps[q] > 0xFFFFFFFFu && value == 0xFFFFFFFFu;
                CHECK_MESSAGE((value == want || saturated), (w * 8u) << "-bit: query " << q << "'s value at byte " << at << " is "
                                                               << value << "; vkGetQueryPoolResults read " << stamps[q]);
                // any value but 0 says available; 1 is what one GPU writes, not what the specification asks
                CHECK_MESSAGE(available != 0u, (w * 8u) << "-bit: query " << q << "'s availability at byte " << at + w
                                                      << " is 0: not available");
                for (VkDeviceSize b = at; b < at + 2u * w; ++b) written[size_t(b)] = true;
            }
            size_t changed = 0u, first = 0u;
            for (size_t b = 0u; b < written.size(); ++b)
                if (!written[b] && bytes[b] != 0xABu && changed++ == 0u) first = b;
            CHECK_MESSAGE(changed == 0u, (w * 8u) << "-bit, from query " << c->firstQuery << ": " << changed
                                                << " bytes the copy should not touch were changed, the first " << first);
        }
        vkDestroyQueryPool(d, pool, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

} // TEST_SUITE
