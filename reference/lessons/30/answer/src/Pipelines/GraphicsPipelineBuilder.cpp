#include "Pch.hpp"   // the standard library, for this module (frg/src/Pipelines/Pch.hpp)
#include <Pipelines/GraphicsPipelineBuilder.hpp>

#include <Descriptors/DescriptorSetLayout.hpp>

using namespace FRG::Descriptors;

namespace FRG::Pipelines
{
//@@ step 16
GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout layout)
{
    desc_.setLayouts.push_back(layout);     // in set order: the first added is set 0
    return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::AddDescriptorSetLayout(const DescriptorSetLayout& layout)
{
    return AddDescriptorSetLayout(layout.Handle());
}
//@@ end
} // namespace FRG::Pipelines
