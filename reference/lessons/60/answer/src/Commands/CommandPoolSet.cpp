#include "Pch.hpp"   // the standard library, for this module (frg/src/Commands/Pch.hpp)
#include <Commands/CommandPoolSet.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;

namespace FRG::Commands
{
//@@ step 8
std::vector<std::string> ValidateRecordingPlan(const std::vector<PlannedRecording>& plan)
{
    std::vector<std::string> messages;
    for (size_t i = 0; i < plan.size(); ++i)
        for (size_t j = i + 1; j < plan.size(); ++j)                  // every pair, once
        {
            const PlannedRecording& a = plan[i];
            const PlannedRecording& b = plan[j];
            if (a.pool != b.pool)
                continue;
            const std::string pool = "pool " + std::to_string(a.pool);
            if (a.thread != b.thread)                                  // two threads at once
                messages.push_back(pool + " is recorded from two threads; a command pool is not internally synchronised");
            else if (a.frame != b.frame)                               // two slots in flight together
                messages.push_back(pool + " is reused across frames; the earlier frame may still be executing");
        }
    return messages;
}
//@@ end

//@@ step 9
Result<std::vector<CommandPool>> CreateCommandPools(const Device& device, const CommandPoolSet& set, uint32_t queueFamily)
{
    std::vector<CommandPool> pools;
    pools.reserve(set.Count());
    for (uint32_t i = 0; i < set.Count(); ++i)                         // IndexFor's order: pool i is index i
    {
        Result<CommandPool> pool = CommandPoolBuilder()
                                       .SetQueueFamily(queueFamily)
                                       .SetTransient(true)             // recorded each frame, reset each frame
                                       .SetResettable(false)           // reset whole, never a buffer alone
                                       .Build(device);
        if (!pool)
            return pool.GetError();                                    // the pools made so far go with the vector
        pools.push_back(std::move(pool).Value());
    }
    return pools;
}
//@@ end

//@@ step 10
Result<void> ResetFramePools(std::vector<CommandPool>& pools, const CommandPoolSet& set, uint32_t frame)
{
    if (pools.size() != set.Count())
        return Error(ErrorCode::InvalidArgument, std::to_string(pools.size()) + " pools for a set of " +
                                                     std::to_string(set.Count()) + ": they were made for another set");
    for (uint32_t thread = 0; thread < set.Threads(); ++thread)       // this frame's pool of every thread
        if (Result<void> reset = pools[set.IndexFor(thread, frame)].Reset(); !reset)
            return reset;
    return {};
}
//@@ end
} // namespace FRG::Commands
