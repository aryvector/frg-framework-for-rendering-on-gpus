// A colleague's predicates: one for each object, packed into the bytes of a buffer that conditional rendering reads.
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

// One byte an object: 1 seen, 0 hidden. A byte is all a yes or no needs.
inline std::vector<uint8_t> WritePredicates(const std::vector<bool>& visible)
{
    std::vector<uint8_t> bytes(visible.size());
    for (size_t k = 0; k < visible.size(); ++k) bytes[k] = visible[k] ? 1u : 0u;
    return bytes;
}

// Where object k's predicate is, for vkCmdBeginConditionalRenderingEXT.
inline uint64_t OffsetOf(uint32_t object)
{
    return object;
}

} // namespace colleague
