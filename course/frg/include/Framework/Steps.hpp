/**
 * @file    Steps.hpp
 * @brief   Named steps, run in order, stopped at the first that fails: what an app's Setup is made of.
 * @details Design discussion: lessons/37-frame-pacing.html
 *
 *              FRG::Core::Result<void> Shadows::Setup()
 *              {
 *                  return FRG::Framework::RunSteps("Setup", {
 *                      {"device",   [&] { return CreateDevice(std::move(features_)); }},
 *                      {"geometry", [&] { return MakeGeometry(); }},
 *                      {"pipeline", [&] { return MakePipeline(); }},
 *                  });
 *              }
 *
 *          The log then says how long each step took, and, if one fails, which and why, once:
 *              Setup: step 1 of 3, device: 41.2 ms
 *              Setup failed at step 2 of 3, geometry: FileNotFound: Shaders/ground.vert  (Ground.cpp:31)
 *          A step may run RunSteps itself; the failure is still logged once, by the innermost, and each RunSteps it
 *          passes through adds its name to the error (Error::Context).
 */
#pragma once

#include <Core/Result.hpp>

#include <functional>
#include <initializer_list>
#include <string>
#include <string_view>

namespace FRG::Framework
{

/// One named step.
struct Step final
{
    std::string                          name;
    std::function<Core::Result<void>()>  run;
};

/**
 * @brief   Runs @p steps in order; returns success, or the first failure, after which no step runs.
 * @par What must hold
 * Each step that succeeds logs at Info, category Steps: "<what>: step k of n, <name>: T ms" (T to one decimal place).
 * The first failure is logged once at Error, category Steps: "<what> failed at step k of n, <name>: " followed by the
 * error's ToString(); a RunSteps that receives a failure from a nested RunSteps does not log it again. The error is
 * returned with the frame "<what>: <name>" added (Error::Context). k counts from 1. An empty list succeeds.
 */
[[nodiscard]] Core::Result<void> RunSteps(std::string_view what, std::initializer_list<Step> steps);

} // namespace FRG::Framework
