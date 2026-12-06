// A colleague's predicates: one for each object, packed into the bytes of a buffer that conditional rendering reads.
#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

namespace colleague
{

// Four bytes an object, 1 seen, 0 hidden: conditional rendering reads a whole 32-bit value at a multiple of 4.
inline std::vector<uint8_t> WritePredicates(const std::vector<bool>& visible)
{
    std::vector<uint8_t> bytes(visible.size() * 4u);
    for (size_t k = 0; k < visible.size(); ++k)
    {
        const uint32_t value = visible[k] ? 1u : 0u;
        std::memcpy(bytes.data() + 4u * k, &value, 4u);
    }
    return bytes;
}

// Where object k's predicate is, for vkCmdBeginConditionalRenderingEXT.
inline uint64_t OffsetOf(uint32_t object)
{
    return 4u * uint64_t(object);
}

} // namespace colleague
