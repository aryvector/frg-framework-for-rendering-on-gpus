// Lesson 113's planted bug 08. Read it after the judge has named it, not before: your tests are meant to find it.
// It records the copy before it checks it, so a copy it refuses is recorded all the same, and one it accepts is recorded twice.
#include "QueryCopy.hpp"

#include <string>

using namespace FRG::Core;

namespace Subject
{

VkDeviceSize QueryResultBytes(VkQueryResultFlags flags) noexcept
{
    const VkDeviceSize value = (flags & VK_QUERY_RESULT_64_BIT) ? 8u : 4u;
    const VkDeviceSize values = (flags & VK_QUERY_RESULT_WITH_AVAILABILITY_BIT) ? 2u : 1u;
    return value * values;
}

VkDeviceSize QueryCopyEnd(const QueryCopy& copy) noexcept
{
    if (copy.queryCount == 0u) return copy.dstOffset;
    const VkDeviceSize steps = copy.queryCount - 1u, last = QueryResultBytes(copy.flags), most = ~VkDeviceSize(0);
    if (copy.dstOffset > most - last || (steps != 0u && copy.stride > (most - last - copy.dstOffset) / steps))
        return most;   // past the end of any buffer, rather than wrapped round to a small number
    return copy.dstOffset + steps * copy.stride + last;
}

std::vector<std::string> QueryCopyProblems(const QueryCopy& copy)
{
    std::vector<std::string> problems;
    auto say = [&](const std::string& what, const char* vuid) {
        problems.push_back(what + " (VUID-vkCmdCopyQueryPoolResults-" + vuid + ")");
    };
    const std::string pool = std::to_string(copy.poolQueries);
    if (copy.firstQuery >= copy.poolQueries)
        say("firstQuery " + std::to_string(copy.firstQuery) + " is not less than the pool's " + pool + " queries",
            "firstQuery-09436");
    if (uint64_t(copy.firstQuery) + copy.queryCount > copy.poolQueries)
        say("firstQuery + queryCount, " + std::to_string(uint64_t(copy.firstQuery) + copy.queryCount) +
                ", is more than the pool's " + pool + " queries",
            "firstQuery-09437");
    if (copy.queryCount > 1u && copy.stride == 0u)
        say("a stride of 0 for " + std::to_string(copy.queryCount) + " queries", "queryCount-09438");
    if (copy.type == VK_QUERY_TYPE_TIMESTAMP && (copy.flags & VK_QUERY_RESULT_PARTIAL_BIT))
        say("VK_QUERY_RESULT_PARTIAL_BIT on a timestamp pool", "queryType-09439");
    if (copy.dstOffset >= copy.bufferSize)
        say("dstOffset " + std::to_string(copy.dstOffset) + " is not less than the buffer's " +
                std::to_string(copy.bufferSize) + " bytes",
            "dstOffset-00819");
    const bool wide = (copy.flags & VK_QUERY_RESULT_64_BIT) != 0u;
    const VkDeviceSize align = wide ? 8u : 4u;
    if (copy.dstOffset % align != 0u || copy.stride % align != 0u)
        say("dstOffset " + std::to_string(copy.dstOffset) + " and stride " + std::to_string(copy.stride) +
                " must be multiples of " + std::to_string(align) + (wide ? " for 64-bit values" : " for 32-bit values"),
            wide ? "flags-00823" : "flags-00822");
    if (copy.queryCount != 0u && QueryCopyEnd(copy) > copy.bufferSize)   // no queries need no storage
        say("the results end at byte " + std::to_string(QueryCopyEnd(copy)) + ", past the buffer's " +
                std::to_string(copy.bufferSize),
            "dstBuffer-00824");
    if ((copy.bufferUsage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)
        say("the buffer was not made for VK_BUFFER_USAGE_TRANSFER_DST_BIT", "dstBuffer-00825");
    return problems;
}

Result<void> RecordQueryCopy(VkCommandBuffer cb, VkQueryPool pool, VkBuffer buffer, const QueryCopy& copy)
{
    vkCmdCopyQueryPoolResults(cb, pool, copy.firstQuery, copy.queryCount, buffer, copy.dstOffset, copy.stride, copy.flags);
    const std::vector<std::string> problems = QueryCopyProblems(copy);
    if (!problems.empty())
    {
        std::string all;
        for (const std::string& p : problems) all += (all.empty() ? "" : "\n") + p;
        return Error(ErrorCode::InvalidArgument, all);
    }
    vkCmdCopyQueryPoolResults(cb, pool, copy.firstQuery, copy.queryCount, buffer, copy.dstOffset, copy.stride, copy.flags);
    return {};
}

} // namespace Subject
