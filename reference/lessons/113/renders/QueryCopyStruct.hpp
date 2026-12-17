// For traces.cpp only (renders/.noship): subject/QueryCopy.hpp's struct, declared again inside each planted bug's
// namespace, so that a planted file's functions take their own QueryCopy and a call is never ambiguous with the
// subject's (argument-dependent lookup would find both).
struct QueryCopy final
{
    VkQueryType        type{VK_QUERY_TYPE_TIMESTAMP};
    uint32_t           poolQueries{0u};
    uint32_t           firstQuery{0u};
    uint32_t           queryCount{0u};
    VkDeviceSize       bufferSize{0u};
    VkBufferUsageFlags bufferUsage{0u};
    VkDeviceSize       dstOffset{0u};
    VkDeviceSize       stride{0u};
    VkQueryResultFlags flags{0u};
};
