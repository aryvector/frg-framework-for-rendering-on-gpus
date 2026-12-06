#include "Pch.hpp"   // the standard library, for this module (frg/src/Commands/Pch.hpp)
#include <Commands/IndirectCommands.hpp>



namespace FRG::Commands
{

//@@ step 7
IndirectLimits QueryIndirectLimits(VkPhysicalDevice physical)
{
    VkPhysicalDeviceFeatures features;
    vkGetPhysicalDeviceFeatures(physical, &features);
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical, &properties);
    return {features.multiDrawIndirect == VK_TRUE, features.drawIndirectFirstInstance == VK_TRUE,
            properties.limits.maxDrawIndirectCount};
}
//@@ end

//@@ step 8
std::vector<std::string> ValidateIndirectDraw(uint64_t bufferSize, VkBufferUsageFlags bufferUsage, uint64_t offset,
                                              uint32_t drawCount, uint32_t stride, uint32_t commandSize,
                                              const IndirectLimits& limits)
{
    // The layer names each rule after its command: a 20-byte command is vkCmdDrawIndexedIndirect's, others vkCmdDrawIndirect's.
    const bool indexed = commandSize == sizeof(VkDrawIndexedIndirectCommand);
    const std::string vuid = indexed ? " (VUID-vkCmdDrawIndexedIndirect-" : " (VUID-vkCmdDrawIndirect-";
    std::vector<std::string> problems;
    if ((bufferUsage & VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT) == 0u)
        problems.push_back("the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)");
    if (offset % 4u != 0u)
        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4" + vuid + "offset-02710)");
    if (drawCount > 1u && !limits.multiDrawIndirect)
        problems.push_back(std::to_string(drawCount) + " draws without the multiDrawIndirect feature" + vuid + "drawCount-02718)");
    if (drawCount > limits.maxDrawIndirectCount)
        problems.push_back(std::to_string(drawCount) + " draws, above maxDrawIndirectCount, " +
                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");
    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))
        problems.push_back("a stride of " + std::to_string(stride) + ", which must be a multiple of 4 and at least the command's " +
                           std::to_string(commandSize) + " bytes" + vuid + (indexed ? "drawCount-00528)" : "drawCount-00476)"));
    const uint64_t needed = IndirectBytesNeeded(offset, drawCount, stride, commandSize);
    if (drawCount > 0u && bufferSize < needed)   // no draws read nothing: the specification has no size rule for them
        problems.push_back("a buffer of " + std::to_string(bufferSize) + " bytes, " + std::to_string(needed) + " needed" + vuid +
                           (drawCount > 1u ? (indexed ? "drawCount-00540)" : "drawCount-00488)")
                                           : (indexed ? "drawCount-00539)" : "drawCount-00487)")));
    return problems;
}
//@@ end

//@@ step 9
std::vector<uint32_t> FirstInstanceViolations(const std::vector<VkDrawIndirectCommand>& commands, const IndirectLimits& limits)
{
    std::vector<uint32_t> violations;
    if (limits.drawIndirectFirstInstance) return violations;   // any firstInstance is allowed
    for (uint32_t i = 0; i < commands.size(); ++i)
        if (commands[i].firstInstance != 0u) violations.push_back(i);
    return violations;
}

std::vector<VkDrawIndirectCommand> BuildSelfIdentifyingDraws(uint32_t count, uint32_t vertexCount)
{
    std::vector<VkDrawIndirectCommand> commands(count);
    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i
    return commands;
}
//@@ end

} // namespace FRG::Commands
