// Fixit 113a: a colleague's test of QueryCopy's alignment rule for 64-bit results. "A copy at offset 4, with a buffer
// too short as well, to be sure it is refused." It passes on the correct QueryCopy, and on one that checks 64-bit
// results against 4 too. Fix the test, not QueryCopy.
#include "QueryCopy.hpp"
#include "TestSupport.hpp"

#include <string>
#include <vector>

using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L113")
{

FRG_TEST("A 64-bit copy at an offset that is not a multiple of 8 is refused with 00823",
         "With VK_QUERY_RESULT_64_BIT, dstOffset and stride must be multiples of 8 "
         "(VUID-vkCmdCopyQueryPoolResults-flags-00823): a check that asks only for 4 lets a misaligned copy through.",
         "Lesson 113, Step 3: what did the layer report for the copy that broke two rules at once?")
{
    QueryCopy c;
    c.type = VK_QUERY_TYPE_TIMESTAMP;
    c.poolQueries = 4u;
    c.queryCount = 4u;
    c.bufferUsage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    c.stride = 24u;
    c.flags = VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
    c.dstOffset = 4u;      // not a multiple of 8, and the only rule broken:
    c.bufferSize = 128u;   // the results end at 4 + 3 * 24 + 16 = 92, inside the buffer
    const std::vector<std::string> problems = QueryCopyProblems(c);
    REQUIRE_MESSAGE(problems.size() == 1u, problems.size() << " problems for a copy that breaks one rule");
    CHECK_MESSAGE(problems[0].ends_with("(VUID-vkCmdCopyQueryPoolResults-flags-00823)"), problems[0]);
}

} // TEST_SUITE
