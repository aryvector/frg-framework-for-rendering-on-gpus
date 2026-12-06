#include "Pch.hpp"   // the standard library, for this module (frg/src/Resources/Pch.hpp)
#include <Resources/Buffer.hpp>

using namespace FRG::Core;

namespace FRG::Resources
{
//@@ step 13
Result<void> Buffer::Flush(VkDeviceSize offset, VkDeviceSize size) const
{
    if (!allocator_)
        return Error(ErrorCode::InvalidArgument, "this buffer owns no memory");   // moved from
    // The buffer's bounds, not the allocation's: the allocation can be larger than the buffer (Lesson 15, Step 14).
    if (offset > size_ || (size != VK_WHOLE_SIZE && size > size_ - offset))
        return Error(ErrorCode::InvalidArgument, "the range runs past the buffer's end");
    return allocator_->Flush(allocation_, offset, size == VK_WHOLE_SIZE ? size_ - offset : size);
}

Result<void> Buffer::Invalidate(VkDeviceSize offset, VkDeviceSize size) const
{
    if (!allocator_)
        return Error(ErrorCode::InvalidArgument, "this buffer owns no memory");
    if (offset > size_ || (size != VK_WHOLE_SIZE && size > size_ - offset))
        return Error(ErrorCode::InvalidArgument, "the range runs past the buffer's end");
    return allocator_->Invalidate(allocation_, offset, size == VK_WHOLE_SIZE ? size_ - offset : size);
}
//@@ end
} // namespace FRG::Resources
