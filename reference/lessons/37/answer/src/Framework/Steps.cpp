#include "Pch.hpp"   // the standard library, for this module (frg/src/Framework/Pch.hpp)
#include <Framework/Steps.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;

namespace FRG::Framework
{
//@@ step 11
namespace
{
std::string OneDecimal(double value)
{
    char text[32];
    std::snprintf(text, sizeof text, "%.1f", value);
    return text;
}
} // namespace

Result<void> RunSteps(std::string_view what, std::initializer_list<Step> steps)
{
    // How deep in RunSteps this thread is, and whether the failure on its way up was logged already (by an inner one).
    // Kept between calls: a thread_local inside a function lives as long as the thread, and is made once.
    thread_local int  depth  = 0;
    thread_local bool logged = false;
    if (depth == 0)
        logged = false;                                   // a new run of steps: nothing logged yet
    ++depth;
    const size_t count = steps.size();
    size_t k = 0;
    for (const Step& step : steps)
    {
        ++k;
        const auto start = std::chrono::steady_clock::now();
        Result<void> result = step.run ? step.run() : Result<void>{Error{ErrorCode::InvalidArgument, "the step has nothing to run"}};
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        if (!result)
        {
            Error error = std::move(result).GetError();
            if (!logged)                                  // the innermost RunSteps logs it, once
            {
                LogError() << LogCategoryName{"Steps"} << std::string(what) << " failed at step " << k << " of " << count
                           << ", " << step.name << ": " << error.ToString() << End();
                logged = true;
            }
            --depth;
            return std::move(error).Context(std::string(what) + ": " + step.name);
        }
        LogInfo() << LogCategoryName{"Steps"} << std::string(what) << ": step " << k << " of " << count << ", " << step.name
                  << ": " << OneDecimal(ms) << " ms" << End();
    }
    --depth;
    return Ok();
}
//@@ end
} // namespace FRG::Framework
