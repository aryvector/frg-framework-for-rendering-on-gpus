#include "Pch.hpp"   // the standard library, for this module (frg/src/FrameGraph/Pch.hpp)
#include <FrameGraph/RenderTargets.hpp>



namespace FRG::FrameGraph
{

//@@ step 7
namespace
{
uint32_t Scaled(uint32_t size, float scale, TargetSize::Rounding rounding)
{
    // In float, as the scale is: 0.1f is a little over 1/10, and 1920 * 0.1f in double is 192.0000029, which rounds up
    // to 193; in float the product is 192 exactly.
    const float exact = float(size) * scale;
    const float rounded = rounding == TargetSize::Rounding::Up ? std::ceil(exact) : std::floor(exact);
    return rounded < 1.0f ? 1u : uint32_t(rounded);   // never below one pixel
}
} // namespace

VkExtent2D ResolveExtent(const TargetSize& size, VkExtent2D output) noexcept
{
    if (size.mode == TargetSize::Mode::Absolute) return {size.width, size.height};
    return {Scaled(output.width, size.scale, size.rounding), Scaled(output.height, size.scale, size.rounding)};
}

std::vector<uint32_t> TargetsToRecreate(const std::vector<TargetSize>& sizes, VkExtent2D oldOutput, VkExtent2D newOutput)
{
    std::vector<uint32_t> recreate;
    for (uint32_t i = 0; i < sizes.size(); ++i)
    {
        const VkExtent2D before = ResolveExtent(sizes[i], oldOutput), after = ResolveExtent(sizes[i], newOutput);
        if (before.width != after.width || before.height != after.height) recreate.push_back(i);   // only a real change
    }
    return recreate;
}
//@@ end

//@@ step 8
VkImageUsageFlags RequiredUsage(const std::vector<TargetUse>& uses) noexcept
{
    VkImageUsageFlags flags = 0u;
    for (const TargetUse use : uses)
        switch (use)
        {
            case TargetUse::ColourWrite: flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; break;
            case TargetUse::DepthWrite: flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT; break;
            case TargetUse::Sampled: flags |= VK_IMAGE_USAGE_SAMPLED_BIT; break;
            case TargetUse::Storage: flags |= VK_IMAGE_USAGE_STORAGE_BIT; break;
            case TargetUse::CopySource: flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT; break;
        }
    return flags;
}

std::vector<std::string> ValidateUses(const std::vector<TargetUse>& uses)
{
    std::vector<std::string> problems;
    if (uses.empty()) problems.push_back("no use: an image's usage cannot be 0");
    const bool colour = std::find(uses.begin(), uses.end(), TargetUse::ColourWrite) != uses.end();
    const bool depth = std::find(uses.begin(), uses.end(), TargetUse::DepthWrite) != uses.end();
    if (colour && depth) problems.push_back("written as both a colour and a depth attachment: a format is one or the other");
    return problems;
}
//@@ end

//@@ step 9
AliasPlan PlanAliases(const std::vector<TargetLifetime>& targets)
{
    AliasPlan plan;
    plan.slotOf.assign(targets.size(), 0u);
    std::vector<uint32_t> order(targets.size());
    std::iota(order.begin(), order.end(), 0u);
    std::stable_sort(order.begin(), order.end(),   // by first use; the same first use in the order given
                     [&](uint32_t a, uint32_t b) { return targets[a].firstPass < targets[b].firstPass; });
    std::vector<uint32_t> busyUntil;   // per slot: its last occupant's last pass
    std::vector<bool> own;             // per slot: a target that loads its contents is in it, alone for good
    for (const uint32_t i : order)
    {
        const TargetLifetime& t = targets[i];
        size_t slot = busyUntil.size();
        if (!t.loadsPreviousContents)
            for (size_t s = 0; s < busyUntil.size() && slot == busyUntil.size(); ++s)
                if (!own[s] && busyUntil[s] < t.firstPass) slot = s;   // strictly before: one pass is live together
        if (slot == busyUntil.size())
        {
            busyUntil.push_back(0u);
            own.push_back(t.loadsPreviousContents);
            plan.slotBytes.push_back(0u);
        }
        busyUntil[slot] = t.lastPass;
        plan.slotBytes[slot] = std::max(plan.slotBytes[slot], t.bytes);   // the slot grows to its largest occupant
        plan.slotOf[i] = uint32_t(slot);
    }
    for (const VkDeviceSize bytes : plan.slotBytes) plan.totalBytes += bytes;
    return plan;
}
//@@ end

//@@ step 10
std::vector<std::string> ValidateAliases(const std::vector<TargetLifetime>& targets, const AliasPlan& plan)
{
    std::vector<std::string> problems;
    if (plan.slotOf.size() != targets.size())
    {
        problems.push_back("the plan places " + std::to_string(plan.slotOf.size()) + " targets, the frame has " + std::to_string(targets.size()));
        return problems;
    }
    bool placed = true;
    for (size_t i = 0; i < targets.size(); ++i)
    {
        const uint32_t s = plan.slotOf[i];
        if (s >= plan.slotBytes.size())
        {
            problems.push_back("target " + std::to_string(i) + " is in slot " + std::to_string(s) + ", the plan has " +
                               std::to_string(plan.slotBytes.size()));
            placed = false;
        }
        else if (plan.slotBytes[s] < targets[i].bytes)
            problems.push_back("slot " + std::to_string(s) + " holds " + std::to_string(plan.slotBytes[s]) + " bytes, target " +
                               std::to_string(i) + " needs " + std::to_string(targets[i].bytes));
    }
    VkDeviceSize sum = 0u;
    for (const VkDeviceSize bytes : plan.slotBytes) sum += bytes;
    if (sum != plan.totalBytes)
        problems.push_back("the plan's total is " + std::to_string(plan.totalBytes) + " bytes, its slots add to " + std::to_string(sum));
    if (!placed) return problems;
    for (size_t a = 0; a < targets.size(); ++a)
        for (size_t b = a + 1; b < targets.size(); ++b)
        {
            if (plan.slotOf[a] != plan.slotOf[b]) continue;
            const uint32_t from = std::max(targets[a].firstPass, targets[b].firstPass);
            const uint32_t to = std::min(targets[a].lastPass, targets[b].lastPass);
            if (from <= to)
                problems.push_back("targets " + std::to_string(a) + " and " + std::to_string(b) + " share slot " +
                                   std::to_string(plan.slotOf[a]) + " and are both live in pass " + std::to_string(from));
        }
    for (size_t a = 0; a < targets.size(); ++a)
    {
        if (!targets[a].loadsPreviousContents) continue;
        for (size_t b = 0; b < targets.size(); ++b)
            if (b != a && plan.slotOf[b] == plan.slotOf[a])
                problems.push_back("target " + std::to_string(a) + " loads what it held last frame, and slot " +
                                   std::to_string(plan.slotOf[a]) + " holds target " + std::to_string(b) + " too");
    }
    return problems;
}
//@@ end

} // namespace FRG::FrameGraph
