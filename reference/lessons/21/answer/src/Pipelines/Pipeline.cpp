#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/Pipeline.hpp>

using namespace FRG::Core;

namespace FRG::Pipelines
{
//@@ step 23
void Pipeline::PipelineDeleter::operator()(VkPipeline handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyPipeline(owner, handle, nullptr);
}

void Pipeline::LayoutDeleter::operator()(VkPipelineLayout handle) const noexcept
{
    // No owner: the layout was the caller's (SetLayout), and is theirs to destroy.
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyPipelineLayout(owner, handle, nullptr);
}

VkPipeline Pipeline::Handle() const noexcept
{
    return pipeline_.Get();
}

VkPipelineLayout Pipeline::Layout() const noexcept
{
    return layout_.Get();
}

VkPipelineBindPoint Pipeline::BindPoint() const noexcept
{
    return bindPoint_;
}

void Pipeline::Bind(VkCommandBuffer commandBuffer) const noexcept
{
    vkCmdBindPipeline(commandBuffer, bindPoint_, pipeline_.Get());
}
//@@ end
} // namespace FRG::Pipelines
