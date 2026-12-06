/**
 * @file    Extensions.hpp
 * @brief   Deciding which extensions and layers to enable.
 * @details The plans are pure logic, with no Vulkan calls, so they are testable without a driver;
 *          EnumerateInstanceExtensions and EnumerateInstanceLayers query Vulkan.
 *          Design discussion: lessons/05-instance.html
 */
#pragma once

#include <string>
#include <vector>

namespace FRG::Devices
{

/// @brief The outcome of matching what we want against what exists.
struct ExtensionPlan final
{
    /// Names to pass to Vulkan. Required first in request order, then optional
    /// ones that were found. Never contains duplicates.
    std::vector<std::string> enable;

    std::vector<std::string> missingRequired;  ///< Empty means good to proceed.
    std::vector<std::string> missingOptional;  ///< Informational only.

    [[nodiscard]] bool Ok() const noexcept { return missingRequired.empty(); }
};

/**
 * @brief   Works out which extensions to enable.
 * @param   available  Names the driver reported.
 * @param   required   Absence of any of these is a failure.
 * @param   optional   Absence of these is fine.
 *
 * @details A name in both @p required and @p optional is treated as required
 *          and appears once. Comparison is exact and case sensitive, because
 *          Vulkan extension names are. Ordering is deterministic so logs and
 *          diffs stay stable.
 */
[[nodiscard]] ExtensionPlan PlanExtensions(const std::vector<std::string>& available,
                                           const std::vector<std::string>& required,
                                           const std::vector<std::string>& optional);

/// @brief Same rules, applied to layer names.
[[nodiscard]] ExtensionPlan PlanLayers(const std::vector<std::string>& available,
                                       const std::vector<std::string>& required,
                                       const std::vector<std::string>& optional);

/**
 * @brief   Instance extensions the loader reports.
 * @par What must hold
 * Every extension the loader reports, however many there are. Asking with an
 * array of a guessed size is the bug that truncates the list on a machine with
 * more extensions than yours; Vulkan's two-call idiom, the count first and
 * then an array that size, which nearly every Vulkan enumeration uses, avoids
 * it. The list holds the names the second call filled in, which may be fewer
 * than the first call counted; empty when the query fails.
 */
///
/// With @p layerName, the extensions that layer offers instead: a layer can bring extensions of its own (the validation
/// layer offers VK_EXT_validation_features). Some of a layer's are in the loader's own list too; some, such as
/// VK_EXT_validation_features, are not.
[[nodiscard]] std::vector<std::string> EnumerateInstanceExtensions(const char* layerName = nullptr);

/// @brief Instance layers the loader reports. Queries Vulkan.
[[nodiscard]] std::vector<std::string> EnumerateInstanceLayers();

} // namespace FRG::Devices