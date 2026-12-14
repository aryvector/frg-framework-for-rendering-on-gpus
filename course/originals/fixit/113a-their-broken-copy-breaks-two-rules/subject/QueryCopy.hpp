/**
 * @file    QueryCopy.hpp
 * @brief   Lesson 113's subject: the rules of one vkCmdCopyQueryPoolResults, checked before it is recorded. You write
 *          its tests, in MyTests.cpp; you do not change it.
 * @details A QueryCopy says what one copy of query results is given, and what the check needs to know of the pool and
 *          the buffer. QueryCopyProblems keeps the copy's rules from the specification, each named by its VUID:
 *            * 09436: firstQuery is less than the pool's number of queries;
 *            * 09437: firstQuery + queryCount is at most the pool's number of queries;
 *            * 09438: with more than one query, the stride is not 0;
 *            * 09439: a timestamp pool's copy has no VK_QUERY_RESULT_PARTIAL_BIT;
 *            * 00819: dstOffset is less than the buffer's size;
 *            * 00822: without VK_QUERY_RESULT_64_BIT, dstOffset and stride are multiples of 4;
 *            * 00823: with VK_QUERY_RESULT_64_BIT, dstOffset and stride are multiples of 8;
 *            * 00824: the buffer holds, from dstOffset, the result of each query (with no queries, there is none);
 *            * 00825: the buffer was made with VK_BUFFER_USAGE_TRANSFER_DST_BIT.
 *          For occlusion and timestamp pools only: their queries give one value each. Query i's result is written at
 *          dstOffset + i * stride: its value, then, with VK_QUERY_RESULT_WITH_AVAILABILITY_BIT, its availability; each
 *          value 8 bytes with VK_QUERY_RESULT_64_BIT, 4 without. So the last query needs its own result, not a whole
 *          stride: the copy ends at dstOffset + (queryCount - 1) * stride + one result. The validation layer, versions
 *          1.3.275 and 1.4.357, asks for dstOffset + queryCount * stride (Lesson 113, Step 4): the check keeps the
 *          specification's words, and says so.
 */
#pragma once

#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace Subject
{

/// @brief   One copy of query results, and what its check needs to know of the pool and the buffer.
struct QueryCopy final
{
    VkQueryType        type{VK_QUERY_TYPE_TIMESTAMP};   ///< the pool's: VK_QUERY_TYPE_OCCLUSION or VK_QUERY_TYPE_TIMESTAMP
    uint32_t           poolQueries{0u};                 ///< how many queries the pool was made with
    uint32_t           firstQuery{0u};
    uint32_t           queryCount{0u};
    VkDeviceSize       bufferSize{0u};                  ///< the destination buffer's size
    VkBufferUsageFlags bufferUsage{0u};                 ///< the usage the destination buffer was made with
    VkDeviceSize       dstOffset{0u};
    VkDeviceSize       stride{0u};
    VkQueryResultFlags flags{0u};
};

/// @brief   The bytes one query's result takes: one value, and its availability when @p flags asks for it; each 8 bytes
///          with VK_QUERY_RESULT_64_BIT, 4 without.
[[nodiscard]] VkDeviceSize QueryResultBytes(VkQueryResultFlags flags) noexcept;

/// @brief   The first byte after what @p copy writes: dstOffset + (queryCount - 1) * stride + one result; dstOffset when
///          queryCount is 0; the largest VkDeviceSize when the sum does not fit in one, which is past the end of every
///          buffer but one of exactly 2^64 - 1 bytes.
[[nodiscard]] VkDeviceSize QueryCopyEnd(const QueryCopy& copy) noexcept;

/// @brief   Every rule @p copy breaks, once each, in the order of the list above, each ending with its VUID in
///          parentheses: "(VUID-vkCmdCopyQueryPoolResults-dstBuffer-00824)". Empty for a copy that keeps them all.
[[nodiscard]] std::vector<std::string> QueryCopyProblems(const QueryCopy& copy);

/// @brief   Records vkCmdCopyQueryPoolResults of @p copy from @p pool into @p buffer, if it keeps every rule. The pool and
///          the buffer must be the ones @p copy describes. Synchronising the copy with what wrote the queries and what
///          reads the buffer is the caller's.
/// @return  InvalidArgument with the problems, one a line, and nothing recorded, when @p copy breaks a rule.
[[nodiscard]] FRG::Core::Result<void> RecordQueryCopy(VkCommandBuffer cb, VkQueryPool pool, VkBuffer buffer, const QueryCopy& copy);

} // namespace Subject
