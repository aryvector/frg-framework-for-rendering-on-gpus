/**
 * @file    GpuSupport.hpp
 * @brief   What the GPU tests share: whether there is a device at all, skipping honestly when there is not, and failing a
 *          test the validation layer objected to.
 * @details From Lesson 05 on, some tests create real Vulkan objects with your code and check what the GPU did: bytes read
 *          back, pixels drawn, a timeout reported as a timeout. Two rules make them fair:
 *
 *            * Whether a device exists is asked with plain Vulkan, never with your code — so a bug in your instance cannot
 *              make the tests quietly skip. No device: the test is recorded as skipped, never as passed, and the summary
 *              says how many.
 *            * A test the validation layer reported an error during fails, and quotes the error — as RunApps' stage 4 does.
 *              Correct pixels from incorrect Vulkan are luck on this machine, not correctness on the next one.
 *
 *          FRG_TEST_NO_GPU=1 in the environment forces the no-device path: every GPU test skips.
 */
#pragma once

#include "TestSupport.hpp"
#include <Core/Log.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace FRG::Test
{
using namespace FRG::Core;

/// @brief  The title of the test running now — set by the reporter, read by FRG_REQUIRE_GPU.
inline std::string& CurrentTitle()
{
    static std::string title;
    return title;
}

/// @brief  Is there a Vulkan device to test on? Asked once, with plain Vulkan: an instance, a count of physical devices.
inline bool GpuAvailable()
{
    static const bool available = [] {
        if (const char* off = std::getenv("FRG_TEST_NO_GPU"); off && std::strcmp(off, "0") != 0 && *off) return false;
        VkApplicationInfo app{};
        app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app.apiVersion = VK_API_VERSION_1_3;
        VkInstanceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        info.pApplicationInfo = &app;
        VkInstance instance = VK_NULL_HANDLE;
        if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) return false;
        uint32_t count = 0u;
        vkEnumeratePhysicalDevices(instance, &count, nullptr);
        vkDestroyInstance(instance, nullptr);
        return count > 0u;
    }();
    return available;
}

/// @brief  Is the Khronos validation layer installed? GPU tests ask for it only where it is: without it they still run,
///         but cannot catch invalid use — the summary says so.
inline bool ValidationLayerAvailable()
{
    static const bool available = [] {
        uint32_t count = 0u;
        if (vkEnumerateInstanceLayerProperties(&count, nullptr) != VK_SUCCESS) return false;
        std::vector<VkLayerProperties> layers(count);
        vkEnumerateInstanceLayerProperties(&count, layers.data());
        for (const VkLayerProperties& l : layers)
            if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0) return true;
        return false;
    }();
    if (!available) Advise(false, "The Vulkan validation layer is not installed, so the GPU tests could not catch invalid use of "
                                  "Vulkan. It comes with the Vulkan SDK.");
    return available;
}

/// @brief  The tests skipped in this run, by title — the reporter counts them apart from those that passed.
inline std::set<std::string>& Skipped()
{
    static std::set<std::string> skipped;
    return skipped;
}

/// @brief  Why a test was skipped on a GPU it could run on in general: "the GPU lacks bresenhamLines". A test skipped
///         for having no device at all has no entry.
inline std::map<std::string, std::string>& SkipReasons()
{
    static std::map<std::string, std::string> reasons;
    return reasons;
}

/// @brief  Counts the validation errors reported from the moment it is made. A GPU test makes one first, and checks it last.
struct ValidationWatch final
{
    uint64_t start = ::FRG::Core::ValidationErrorsOnThisThread();
    [[nodiscard]] uint64_t New() const noexcept { return ::FRG::Core::ValidationErrorsOnThisThread() - start; }
};

/// @brief  A plain reading of the errors reported at destruction, which name the call that found them, not the mistake:
///         the mistake is whatever was still alive.
inline std::string ExplainValidation(const std::string& error)
{
    if (error.find("vkDestroyDevice") != std::string::npos)
        return " - that is, something made from the device was still alive when the device was destroyed: a leak, not a mistake "
               "in this test's main step";
    if (error.find("vkDestroyInstance") != std::string::npos)
        return " - that is, something made from the instance (a device, a messenger) was still alive when the instance was destroyed";
    return "";
}

} // namespace FRG::Test

namespace doctest {
/// A Result prints as what it holds - "a value", or its error's detail - not as {?}. A template: it costs nothing until used.
template <typename T> struct StringMaker<::FRG::Core::Result<T>> {
    static String convert(const ::FRG::Core::Result<T>& r) { return r ? String("a value") : String(("an error: " + r.GetError().Detail()).c_str()); }
};
} // namespace doctest

/// First line of every GPU test: without a device the test is recorded as skipped, and returns.
#define FRG_REQUIRE_GPU()                                                                                              \
    do {                                                                                                               \
        if (!::FRG::Test::GpuAvailable()) {                                                                            \
            ::FRG::Test::Skipped().insert(::FRG::Test::CurrentTitle());                               \
            return;                                                                                                    \
        }                                                                                                              \
    } while (false)

/// After FRG_REQUIRE_GPU, in a test that needs more of the GPU than every GPU has: unless @p COND, the test is recorded
/// as skipped, with @p REASON ("the GPU lacks VK_EXT_line_rasterization") printed beside it, and returns.
#define FRG_REQUIRE_GPU_SUPPORT(COND, REASON)                                                                          \
    do {                                                                                                               \
        if (!(COND)) {                                                                                                 \
            ::FRG::Test::Skipped().insert(::FRG::Test::CurrentTitle());                                                \
            ::FRG::Test::SkipReasons()[::FRG::Test::CurrentTitle()] = (REASON);                                        \
            return;                                                                                                    \
        }                                                                                                              \
    } while (false)

/// Last line of every GPU test: no validation error since the watch was made.
#define FRG_CHECK_NO_VALIDATION_ERRORS(WATCH)                                                                          \
    CHECK_MESSAGE((WATCH).New() == 0u,                                                                                 \
                  "the validation layer reported " << (WATCH).New() << " error(s) during this test; the last: "        \
                      << ::FRG::Core::LastValidationErrorOnThisThread()                                                      \
                      << ::FRG::Test::ExplainValidation(::FRG::Core::LastValidationErrorOnThisThread()))
