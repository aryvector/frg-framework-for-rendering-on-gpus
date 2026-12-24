/**
 * @file    Run.hpp
 * @brief   Running an app: main.cpp's one line.
 * @details Design discussion: lessons/37-frame-pacing.html
 *
 *              #include <Framework/Run.hpp>
 *              #include "Triangle.hpp"
 *              int main(int argc, char** argv) { return FRG::Framework::Run<Apps::Triangle>(argc, argv); }
 *
 *          The app's folder holds its Source/ (the shaders) and Output/. RunApps gives each app its folder in the course
 *          as FRG_APP_FOLDER; without it, the folder of the .exe itself, so an app copied to another place or another PC,
 *          with Source/ beside it, finds its shaders however it is started.
 */
#pragma once

#include <Framework/App.hpp>

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>

#if !defined(FRG_APP_FOLDER) && defined(_WIN32)
// Windows' own declaration (<windows.h> declares it the same way), so this header does not pull in <windows.h>.
extern "C" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(struct HINSTANCE__* module, wchar_t* name,
                                                                            unsigned long size);
#endif

namespace FRG::Framework
{

/// @brief  The app's folder: FRG_APP_FOLDER when the build defines it, else the folder of the running program (the
///         current folder if the system cannot say).
[[nodiscard]] inline std::filesystem::path AppFolder()
{
#if defined(FRG_APP_FOLDER)
    return FRG_APP_FOLDER;
#elif defined(_WIN32)
    std::wstring exe(32768u, L'\0');                    // the longest path Windows has
    const unsigned long n = GetModuleFileNameW(nullptr, exe.data(), static_cast<unsigned long>(exe.size()));
    if (n == 0u || n >= exe.size())
        return ".";
    exe.resize(n);
    return std::filesystem::path(exe).parent_path();
#else
    std::error_code failed;
    const std::filesystem::path exe = std::filesystem::read_symlink("/proc/self/exe", failed);   // Linux
    return failed ? std::filesystem::path(".") : exe.parent_path();
#endif
}

/**
 * @brief   Makes the app with @p make and runs it with the command line @p argc, @p argv, from the folder @p appFolder
 *          (where Source/ is). The app is destroyed before the run's summary is written, so a validation error its
 *          destruction causes is counted.
 * @details In order: the standard options and the app's are parsed (--help prints them all, then stops); the output
 *          folder is made and the log file opened in it, holding every line logged so far; Setup; ExecuteIteration
 *          --frames times, each after the wait for the frame that last used its slot (the frame before, with one slot:
 *          App::SetFramesInFlight), and each followed by the capture of the captured frame (after its own fence: the
 *          target, then each image the frame asked for with Frame::Capture) and the present; then the wait for every
 *          frame still running; Cleanup, after a failure too, with the device
 *          idle; then the run summary. With more than one slot the summary also says "frames in flight: N, waits: W",
 *          W being how many times a slot was reused while its last frame might still run.
 * @return  0: Setup, every frame and Cleanup returned Ok, and the validation layer reported no error; or --help or
 *          --list_gpus, which print what they list and stop.
 *          1, in two cases. The output folder or its log file could not be made: that error is logged, and nothing
 *          runs. Or something failed after that: the log's last line is "Finished: FAILED, exit code 1", and
 *          <name>.run.txt in the output folder says whether Setup failed ("setup: FAILED"), how many frames ran, how
 *          many validation errors there were, and "result: FAILED".
 *          2: the command line was refused (nothing was run).
 * @note    The framework does not log the Error that an app's Setup, ExecuteIteration or Cleanup returns. It reaches
 *          the log only if the code that made it logged it: the engine's Create functions and RunSteps do, and the
 *          validation layer logs what it reports. Core::Call logs nothing, so a VulkanCallFailed it returns, with no
 *          layer message, is in no log line; an app that wants it there logs it before returning it. An error the
 *          framework finds itself (a frame that did not Submit exactly once, Setup without CreateDevice) is logged.
 */
[[nodiscard]] int RunApp(const std::function<std::unique_ptr<App>()>& make, int argc, const char* const* argv,
                         const std::filesystem::path& appFolder);

/// @brief  Makes an @p AppT (its constructor declares its options) and runs it: what main.cpp returns.
template <class AppT>
[[nodiscard]] int Run(int argc, char** argv)
{
    static_assert(std::is_base_of_v<App, AppT>, "Run<AppT>: AppT must derive from FRG::Framework::App");
    return RunApp([] { return std::unique_ptr<App>(std::make_unique<AppT>()); }, argc, argv, AppFolder());
}

} // namespace FRG::Framework
