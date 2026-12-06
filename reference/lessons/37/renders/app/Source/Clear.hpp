#pragma once

#include <Common/Colour.hpp>
#include <Framework/App.hpp>

namespace Apps
{
/// Clears its target to one colour, every frame: about the smallest app the framework can run.
class Clear final : public FRG::Framework::App
{
public:
    Clear();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    FRG::Common::Colour colour_{};
    uint32_t failAt_{0u};        // --fail_at 2: Setup's second step fails, to see a failure in the log
    bool wrongLayout_{false};    // --wrong_layout: the target is left in GENERAL, to see the layer fail a run
};
} // namespace Apps
