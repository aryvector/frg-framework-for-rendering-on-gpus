#include "Pch.hpp"   // the standard library, for this module (frg/src/FrameGraph/Pch.hpp)
#include <FrameGraph/RenderPass.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;

namespace FRG::FrameGraph
{
//@@ step 7
FRG_LOG_CATEGORY_FILE(RenderPass)

AttachmentUse UseIn(const SubpassDesc& subpass, uint32_t attachment) noexcept
{
    for (uint32_t c : subpass.colour)
        if (c == attachment)
            return AttachmentUse::Colour;
    for (uint32_t i : subpass.input)
        if (i == attachment)
            return AttachmentUse::Input;
    if (subpass.depth && *subpass.depth == attachment)
        return AttachmentUse::Depth;
    return AttachmentUse::None;
}
//@@ end

//@@ step 8
namespace
{
struct Masks
{
    VkPipelineStageFlags2 stage{0u};
    VkAccessFlags2        access{0u};
    bool                  writes{false};
};

Masks MasksOf(AttachmentUse use) noexcept
{
    switch (use)
    {
    case AttachmentUse::Colour:
        return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true};
    case AttachmentUse::Input:
        return {VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT, false};
    case AttachmentUse::Depth:
        return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true};
    case AttachmentUse::None:
        break;
    }
    return {};
}

bool IsDepth(VkFormat format) noexcept
{
    return (AspectFromFormat(format) & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u;
}

void Merge(std::vector<DependencyDesc>& out, const DependencyDesc& d)
{
    for (DependencyDesc& e : out)
        if (e.src == d.src && e.dst == d.dst)              // one dependency for a pair: the masks together
        {
            e.srcStage |= d.srcStage;
            e.srcAccess |= d.srcAccess;
            e.dstStage |= d.dstStage;
            e.dstAccess |= d.dstAccess;
            e.byRegion = e.byRegion && d.byRegion;
            return;
        }
    out.push_back(d);
}
} // namespace

std::vector<DependencyDesc> DeriveDependencies(const RenderPassDesc& desc, Usage after)
{
    std::vector<DependencyDesc> out;
    const uint32_t count = static_cast<uint32_t>(desc.subpasses.size());
    for (uint32_t a = 0; a < desc.attachments.size(); ++a)
    {
        std::optional<uint32_t> lastUse;
        for (uint32_t s = 0; s < count; ++s)
            if (UseIn(desc.subpasses[s], a) != AttachmentUse::None)
                lastUse = s;
        const bool stored = desc.attachments[a].store == VK_ATTACHMENT_STORE_OP_STORE;      // kept: read after the pass
        bool written = desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_CLEAR ||
                       desc.attachments[a].load == VK_ATTACHMENT_LOAD_OP_DONT_CARE;       // a load with a write access
        for (uint32_t s = 0; s < count; ++s)
        {
            const AttachmentUse use = UseIn(desc.subpasses[s], a);
            if (use == AttachmentUse::Colour || use == AttachmentUse::Depth)
                written = true;
        }
        // STORE and DONT_CARE write; NONE is DONT_CARE once the render pass has written the attachment
        const bool storeWrites = desc.attachments[a].store != VK_ATTACHMENT_STORE_OP_NONE || written;
        const Masks store = IsDepth(desc.attachments[a].format)
            ? Masks{VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true}
            : Masks{VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true};
        auto masksAt = [&](uint32_t s) {                     // the use's masks, and the store's at the last use
            Masks m = MasksOf(UseIn(desc.subpasses[s], a));
            if (storeWrites && s == *lastUse)
            {
                m.stage |= store.stage;
                m.access |= store.access;
                m.writes = true;
            }
            return m;
        };
        for (uint32_t s = 0; s < count; ++s)
        {
            if (UseIn(desc.subpasses[s], a) == AttachmentUse::None)
                continue;
            for (uint32_t e = 0; e < s; ++e)                 // every earlier use, as Lesson 65's DependenciesOf
            {
                if (UseIn(desc.subpasses[e], a) == AttachmentUse::None)
                    continue;
                const Masks before = masksAt(e);
                const Masks now = masksAt(s);
                if (before.writes || now.writes)             // two reads need nothing between them
                    Merge(out, DependencyDesc{e, s, before.stage, before.access & kWriteAccesses, now.stage, now.access, true});
            }
        }
        if (lastUse && stored)                               // what comes after reads what was stored
        {
            const Masks before = masksAt(*lastUse);
            const StageAccess next = StageAccessFor(after);  // Lesson 66's table
            Merge(out, DependencyDesc{*lastUse, VK_SUBPASS_EXTERNAL, before.stage, before.access & kWriteAccesses,
                                      next.stage, next.access, false});
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const DependencyDesc& x, const DependencyDesc& y) {
        return x.src != y.src ? x.src < y.src : x.dst < y.dst;   // VK_SUBPASS_EXTERNAL is the largest uint32_t: last
    });
    return out;
}
//@@ end

//@@ step 9
namespace
{
std::string Subpass(uint32_t s)
{
    return "subpass " + std::to_string(s);
}

bool Supports(VkPipelineStageFlags2 stage, VkAccessFlags2 access) noexcept
{
    if ((stage & (VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT | VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT)) != 0u)
        return true;
    constexpr VkAccessFlags2 colour = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    constexpr VkAccessFlags2 depth = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    constexpr VkPipelineStageFlags2 tests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    if ((access & VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT) && !(stage & VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT))
        return false;
    if ((access & colour) && !(stage & VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT))
        return false;
    if ((access & depth) && !(stage & tests))
        return false;
    return true;
}
} // namespace

std::vector<std::string> ValidateRenderPass(const RenderPassDesc& desc)
{
    std::vector<std::string> messages;
    const uint32_t count = static_cast<uint32_t>(desc.attachments.size());
    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)
    {
        auto check = [&](const char* what, uint32_t a, AttachmentUse use) {
            if (a >= count)
            {
                messages.push_back(Subpass(s) + ": " + what + " attachment " + std::to_string(a) + ": there are only " +
                                   std::to_string(count) + " attachments");
                return;
            }
            if (use == AttachmentUse::Depth && !IsDepth(desc.attachments[a].format))
                messages.push_back(Subpass(s) + ": depth attachment " + std::to_string(a) + " has a format with no depth aspect");
            if (use == AttachmentUse::Colour && IsDepth(desc.attachments[a].format))   // an input may be either
                messages.push_back(Subpass(s) + ": " + what + " attachment " + std::to_string(a) + " has a depth format");
        };
        for (uint32_t a : desc.subpasses[s].colour)
            check("colour", a, AttachmentUse::Colour);
        for (uint32_t a : desc.subpasses[s].input)
            check("input", a, AttachmentUse::Input);
        if (desc.subpasses[s].depth)
            check("depth", *desc.subpasses[s].depth, AttachmentUse::Depth);
    }
    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)
        for (uint32_t a : desc.subpasses[s].colour)
            for (uint32_t i : desc.subpasses[s].input)
                if (a == i)
                    messages.push_back(Subpass(s) + ": attachment " + std::to_string(a) +
                                       " is both colour and input: a feedback loop, which this engine does not support");
    for (size_t k = 0; k < desc.dependencies.size(); ++k)
    {
        const DependencyDesc& d = desc.dependencies[k];
        const std::string name = "dependency " + std::to_string(k);
        if (d.src != VK_SUBPASS_EXTERNAL && d.dst != VK_SUBPASS_EXTERNAL && d.src > d.dst)
            messages.push_back(name + ": from " + Subpass(d.src) + " to the earlier " + Subpass(d.dst) +
                               " (VUID-VkSubpassDependency2-srcSubpass-03084)");
        if (!Supports(d.srcStage, d.srcAccess))
            messages.push_back(name + ": a source access its stages cannot do (VUID-VkSubpassDependency2-srcAccessMask-03088)");
        if (!Supports(d.dstStage, d.dstAccess))
            messages.push_back(name + ": a destination access its stages cannot do (VUID-VkSubpassDependency2-dstAccessMask-03089)");
    }
    for (uint32_t s = 0; s < desc.subpasses.size(); ++s)
        for (uint32_t a : desc.subpasses[s].input)
        {
            if (a >= count)
                continue;
            std::optional<uint32_t> writer;                  // the latest earlier subpass that wrote it
            for (uint32_t e = 0; e < s; ++e)
            {
                const AttachmentUse use = UseIn(desc.subpasses[e], a);
                if (use == AttachmentUse::Colour || use == AttachmentUse::Depth)
                    writer = e;
            }
            if (!writer)
                continue;
            bool covered = false;
            for (const DependencyDesc& d : desc.dependencies)
                if (d.src == *writer && d.dst == s &&
                    (d.dstStage & (VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT |
                                   VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT)) &&
                    (d.dstAccess & (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_MEMORY_READ_BIT)))
                    covered = true;
            if (!covered)
                messages.push_back(Subpass(s) + " reads attachment " + std::to_string(a) + ", which " + Subpass(*writer) +
                                   " wrote: A dependency between subpasses " + std::to_string(*writer) + " and " +
                                   std::to_string(s) + " must exist but one is not specified");
        }
    return messages;
}
//@@ end

//@@ step 10
VkRenderPassCreateInfo2 MakeRenderPassCreateInfo(const RenderPassDesc& desc, RenderPassStorage& storage)
{
    storage = RenderPassStorage{};
    for (const AttachmentDesc& a : desc.attachments)
    {
        VkAttachmentDescription2 x{};
        x.sType = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2;
        x.format = a.format;
        x.samples = a.samples;
        x.loadOp = a.load;
        x.storeOp = a.store;
        x.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        x.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        x.initialLayout = a.initialLayout;
        x.finalLayout = a.finalLayout;
        storage.attachments.push_back(x);
    }
    size_t references = 0u;
    for (const SubpassDesc& s : desc.subpasses)
        references += s.colour.size() + s.input.size() + (s.depth ? 1u : 0u);
    storage.references.reserve(references);                 // its whole size before the first pointer into it
    auto reference = [&](uint32_t a, VkImageLayout layout) {
        VkAttachmentReference2 r{};
        r.sType = VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2;
        r.attachment = a;
        r.layout = layout;
        r.aspectMask = a < desc.attachments.size() ? AspectFromFormat(desc.attachments[a].format) : VkImageAspectFlags{VK_IMAGE_ASPECT_COLOR_BIT};
        storage.references.push_back(r);
        return &storage.references.back();
    };
    for (const SubpassDesc& s : desc.subpasses)
    {
        VkSubpassDescription2 x{};
        x.sType = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2;
        x.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        x.colorAttachmentCount = static_cast<uint32_t>(s.colour.size());
        for (size_t k = 0; k < s.colour.size(); ++k)
        {
            VkAttachmentReference2* r = reference(s.colour[k], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            if (k == 0u)
                x.pColorAttachments = r;                     // the rest follow it in the vector
        }
        x.inputAttachmentCount = static_cast<uint32_t>(s.input.size());
        for (size_t k = 0; k < s.input.size(); ++k)
        {
            VkAttachmentReference2* r = reference(s.input[k], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            if (k == 0u)
                x.pInputAttachments = r;
        }
        if (s.depth)
            x.pDepthStencilAttachment = reference(*s.depth, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
        storage.subpasses.push_back(x);
    }
    storage.barriers.reserve(desc.dependencies.size());     // the dependencies point into it
    for (const DependencyDesc& d : desc.dependencies)
    {
        VkMemoryBarrier2 b{};
        b.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
        b.srcStageMask = d.srcStage;
        b.srcAccessMask = d.srcAccess;
        b.dstStageMask = d.dstStage;
        b.dstAccessMask = d.dstAccess;
        storage.barriers.push_back(b);
        VkSubpassDependency2 x{};
        x.sType = VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2;
        x.pNext = &storage.barriers.back();                  // the synchronization2 masks
        x.srcSubpass = d.src;
        x.dstSubpass = d.dst;
        x.dependencyFlags = d.byRegion ? VkDependencyFlags{VK_DEPENDENCY_BY_REGION_BIT} : 0u;
        storage.dependencies.push_back(x);
    }
    VkRenderPassCreateInfo2 info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2;
    info.attachmentCount = static_cast<uint32_t>(storage.attachments.size());
    info.pAttachments = storage.attachments.data();
    info.subpassCount = static_cast<uint32_t>(storage.subpasses.size());
    info.pSubpasses = storage.subpasses.data();
    info.dependencyCount = static_cast<uint32_t>(storage.dependencies.size());
    info.pDependencies = storage.dependencies.data();
    return info;
}
//@@ end

//@@ step 11
void RenderPass::RenderPassDeleter::operator()(VkRenderPass handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyRenderPass(owner, handle, nullptr);
}

VkRenderPass RenderPass::Handle() const noexcept
{
    return pass_.Get();
}

uint32_t RenderPass::SubpassCount() const noexcept
{
    return subpasses_;
}

Result<RenderPass> RenderPass::Create(const Device& device, const RenderPassDesc& desc)
{
    if (const std::vector<std::string> problems = ValidateRenderPass(desc); !problems.empty())
    {
        std::string all;
        for (const std::string& p : problems)
            all += "\n  " + p;
        Error error(ErrorCode::InvalidArgument, "the render pass is not valid:" + all);
        LogError() << LogCategory() << error << End();
        return error;
    }
    RenderPassStorage storage;
    const VkRenderPassCreateInfo2 info = MakeRenderPassCreateInfo(desc, storage);
    VkRenderPass handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateRenderPass2(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateRenderPass2", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    RenderPass pass;
    pass.pass_ = UniqueHandle<VkRenderPass, RenderPassDeleter>(handle, RenderPassDeleter{device.Handle()});
    pass.subpasses_ = static_cast<uint32_t>(desc.subpasses.size());
    return pass;
}

void Framebuffer::FramebufferDeleter::operator()(VkFramebuffer handle) const noexcept
{
    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)
        vkDestroyFramebuffer(owner, handle, nullptr);
}

VkFramebuffer Framebuffer::Handle() const noexcept
{
    return framebuffer_.Get();
}

Result<Framebuffer> Framebuffer::Create(const Device& device, const RenderPass& pass, std::span<const VkImageView> views,
                                        VkExtent2D extent)
{
    VkFramebufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    info.renderPass = pass.Handle();
    info.attachmentCount = static_cast<uint32_t>(views.size());
    info.pAttachments = views.data();
    info.width = extent.width;
    info.height = extent.height;
    info.layers = 1u;
    VkFramebuffer handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateFramebuffer(device.Handle(), &info, nullptr, &handle); result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkCreateFramebuffer", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    Framebuffer framebuffer;
    framebuffer.framebuffer_ = UniqueHandle<VkFramebuffer, FramebufferDeleter>(handle, FramebufferDeleter{device.Handle()});
    return framebuffer;
}
//@@ end

//@@ step 12
void BeginRenderPass(VkCommandBuffer commandBuffer, const RenderPass& pass, const Framebuffer& framebuffer, VkRect2D area,
                     std::span<const VkClearValue> clears, VkSubpassContents contents)
{
    VkRenderPassBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    begin.renderPass = pass.Handle();
    begin.framebuffer = framebuffer.Handle();
    begin.renderArea = area;
    begin.clearValueCount = static_cast<uint32_t>(clears.size());   // one per attachment, by index
    begin.pClearValues = clears.data();
    VkSubpassBeginInfo subpass{};
    subpass.sType = VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO;
    subpass.contents = contents;
    vkCmdBeginRenderPass2(commandBuffer, &begin, &subpass);
}

void NextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents)
{
    VkSubpassBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO;
    begin.contents = contents;                            // how the next subpass's commands come
    VkSubpassEndInfo end{};
    end.sType = VK_STRUCTURE_TYPE_SUBPASS_END_INFO;
    vkCmdNextSubpass2(commandBuffer, &begin, &end);
}

void EndRenderPass(VkCommandBuffer commandBuffer)
{
    VkSubpassEndInfo end{};
    end.sType = VK_STRUCTURE_TYPE_SUBPASS_END_INFO;
    vkCmdEndRenderPass2(commandBuffer, &end);
}
//@@ end
} // namespace FRG::FrameGraph
