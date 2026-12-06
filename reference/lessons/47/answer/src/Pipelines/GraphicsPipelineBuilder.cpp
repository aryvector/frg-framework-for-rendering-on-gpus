#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/GraphicsPipelineBuilder.hpp>

#include <Pipelines/Pipeline.hpp>



namespace FRG::Pipelines
{
// Lesson 21's builder, and what Lessons 22 to 45 added to it, stay as you wrote them there.

//@@ step 13
GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(VkPipelineCache cache)
{
    desc_.cache = cache;   // Build hands it to vkCreateGraphicsPipelines; VK_NULL_HANDLE is no cache
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::SetCache(const PipelineCache& cache)
{
    return SetCache(cache.Handle());
}
//@@ end
} // namespace FRG::Pipelines
