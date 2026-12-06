#include "Pch.hpp"   // the standard library, for this module (frg/src/Framework/Pch.hpp)
#include <Framework/App.hpp>
#include <FrameGraph/RenderPass.hpp>

using namespace FRG::Core;
using namespace FRG::FrameGraph;

namespace FRG::Framework
{
//@@ step 15
Result<std::vector<Framebuffer>> App::MakeTargetFramebuffers(const RenderPass& pass, std::span<const VkImageView> others) const
{
    std::vector<Framebuffer> framebuffers;
    for (const TargetImage& target : TargetImages())
    {
        std::vector<VkImageView> views{target.View()};    // the target is attachment 0 ...
        views.insert(views.end(), others.begin(), others.end());   // ... then the app's own, in order
        auto made = Framebuffer::Create(Device(), pass, views, target.Extent());
        if (!made)
            return made.GetError();                       // Create logged it
        framebuffers.push_back(std::move(made).Value());
    }
    return framebuffers;
}
//@@ end
} // namespace FRG::Framework
