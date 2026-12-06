// Lesson 113: your tests of QueryCopy (subject/QueryCopy.hpp). Write each body; keep each title as it is: the judge's
// report and the lesson's page name the tests by them. As shipped, every test checks nothing, so each passes and
// proves nothing: run JudgeTests.bat 113 to see what that misses.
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

FRG_TEST("Each rule broken alone is reported once, with its own VUID",
         "A check is only as good as its rules: one left out, or reported with the wrong VUID, is found only by a case "
         "that breaks that rule and no other, so that nothing else can be what was reported.",
         "A copy that keeps every rule, and gives no problem. Then, for each rule, the same copy with that rule alone "
         "broken: exactly one problem, ending with that rule's VUID in parentheses.")
{
    // your test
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
