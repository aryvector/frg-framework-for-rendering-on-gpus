// Window: an empty window. Each frame clears it to a colour that drifts slowly, so you can see the frames go by.
#pragma once

#include <Framework/App.hpp>

namespace Apps
{

class Window final : public FRG::Framework::App
{
public:
    Window();
    FRG::Core::Result<void> Setup() override;
    FRG::Core::Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override;

private:
    float speed_{1.f};   // --speed 3: the colour drifts three times as fast
};

} // namespace Apps
