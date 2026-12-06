#include "Pch.hpp"   // the standard library, for this module (frg/src/Resources/Pch.hpp)
#include <Resources/Buffer.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;

namespace FRG::Resources
{
//@@ step 26
void Buffer::BindAsVertexBuffer(VkCommandBuffer commandBuffer, uint32_t binding, VkDeviceSize offset) const
{
    if ((usage_ & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) == 0u)
    {
        AssertionFailed("vertex buffer usage", "a buffer made without VK_BUFFER_USAGE_VERTEX_BUFFER_BIT bound as a vertex buffer");
        return;                                           // nothing recorded: Vulkan would refuse it
    }
    const VkBuffer handle = buffer_.Get();
    vkCmdBindVertexBuffers(commandBuffer, binding, 1u, &handle, &offset);
}

void Buffer::BindAsIndexBuffer(VkCommandBuffer commandBuffer, VkIndexType type, VkDeviceSize offset) const
{
    if ((usage_ & VK_BUFFER_USAGE_INDEX_BUFFER_BIT) == 0u)
    {
        AssertionFailed("index buffer usage", "a buffer made without VK_BUFFER_USAGE_INDEX_BUFFER_BIT bound as an index buffer");
        return;
    }
    vkCmdBindIndexBuffer(commandBuffer, buffer_.Get(), offset, type);
}
//@@ end
} // namespace FRG::Resources
