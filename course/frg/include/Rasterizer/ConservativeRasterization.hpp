/**
 * @file    ConservativeRasterization.hpp
 * @brief   Rasterization that covers every pixel a triangle touches, or only those it covers whole
 *          (VK_EXT_conservative_rasterization): what the device supports, the rules of the pipeline state, the state
 *          itself, and a CPU model of both modes to check a GPU's pixels against.
 * @details Design discussion: lessons/104-conservative-rasterisation-enabled.html
 *
 *          The specification's words: "When overestimation is enabled, if any part of the primitive, including its
 *          edges, covers any part of the rectangular pixel area, including its sides, then a fragment is generated with
 *          all coverage samples turned on", and "When underestimation
 *          is enabled, fragments are only generated if the rectangular pixel area is fully covered by the generating
 *          primitive". A device may grow the primitive further, by primitiveOverestimationSize at each edge, and a
 *          pipeline may ask for more, extraPrimitiveOverestimationSize. The CPU model grows the pixel instead, which
 *          is the same only for edges along x or y. The course's GPU does not offer the extension
 *          (Lesson 104, Step 2): the CPU model here was measured against Lesson 103's clipping, and no GPU drew with
 *          the extension for this course.
 */
#pragma once

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace FRG::Rasterizer
{

/// @brief What the device supports of conservative rasterization: its properties, all 0 or false without the extension.
struct ConservativeSupport final
{
    bool  extension{false};                            ///< the device has VK_EXT_conservative_rasterization
    float primitiveOverestimationSize{0.0f};           ///< pixels added at each edge, always, in OVERESTIMATE
    float maxExtraPrimitiveOverestimationSize{0.0f};   ///< the most a pipeline may add on top
    float extraPrimitiveOverestimationSizeGranularity{0.0f};
    bool  primitiveUnderestimation{false};             ///< VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT is supported
    bool  conservativePointAndLineRasterization{false};///< points and lines too, not only triangles
    bool  degenerateTrianglesRasterized{false};        ///< false: triangles that become zero area are culled
    bool  fullyCoveredFragmentShaderInputVariable{false}; ///< the FullyCoveredEXT built-in
};

/// @brief What @p physical supports; the properties are asked for only when it has the extension.
[[nodiscard]] ConservativeSupport QueryConservative(VkPhysicalDevice physical);

/**
 * @brief   What is wrong with drawing @p topology in @p mode with @p extraSize; empty when nothing. Nothing at all for
 *          VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT. Otherwise:
 *          * the device without the extension. Layers 1.3.275 and 1.4.357 said nothing of the state chained there
 *            (errors and warnings, through renders/measure104.cpp's messenger, which returns VK_FALSE), and the
 *            pipeline was made (Lesson 104, Step 2): the engine checks it itself. It sees what the device offers, not
 *            whether the extension was enabled at device creation, which the specification also needs;
 *          * in every mode, @p extraSize outside 0 to maxExtraPrimitiveOverestimationSize, a NaN included
 *            (VUID-VkPipelineRasterizationConservativeStateCreateInfoEXT-extraPrimitiveOverestimationSize-01769,
 *            which has no condition on the mode: UNDERESTIMATE ignores the size, but it must still be in range);
 *          * UNDERESTIMATE without primitiveUnderestimation;
 *          * a point or line topology without conservativePointAndLineRasterization
 *            (VUID-VkGraphicsPipelineCreateInfo-conservativePointAndLineRasterization-08892: in 1.4.357, any
 *            "effective rasterization input topology" in the point or line class, the two line topologies with
 *            adjacency included; 1.3.275's named only POINT_LIST, LINE_LIST and LINE_STRIP). Only the topology is
 *            given: points or lines a geometry, tessellation or mesh shader makes, or a polygon mode of lines or
 *            points, are not seen here; and a geometry shader that turns lines into triangles is refused all the same.
 */
[[nodiscard]] std::vector<std::string> ValidateConservative(const ConservativeSupport& support, VkConservativeRasterizationModeEXT mode,
                                                            float extraSize, VkPrimitiveTopology topology);

/// @brief The structure to chain to VkPipelineRasterizationStateCreateInfo: @p mode, and @p extraSize, which only
///        OVERESTIMATE reads.
[[nodiscard]] VkPipelineRasterizationConservativeStateCreateInfoEXT ConservativeState(VkConservativeRasterizationModeEXT mode,
                                                                                    float extraSize) noexcept;

/// @brief Whether the triangle @p triangle (x0, y0, x1, y1, x2, y2, in pixels) touches pixel (@p x, @p y), the pixel's
///        square grown by @p grow at each side: the triangle and the square share a point, edges and corners included.
///        By separating axes, in double. Growing the pixel's square is this model's stand-in for a device's growth of
///        the primitive at its edges: the same for edges along x or y, not for slanted ones, and checked against no
///        device (Lesson 104, Step 3).
[[nodiscard]] bool OverestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y, float grow = 0.0f) noexcept;

/// @brief Whether the triangle covers pixel (@p x, @p y) whole: all four of its corners inside it, edges included.
[[nodiscard]] bool UnderestimateCovers(std::span<const float, 6> triangle, uint32_t x, uint32_t y) noexcept;

/// @brief How many pixels of a @p width x @p height grid the triangle covers in @p mode (OVERESTIMATE with @p grow,
///        or UNDERESTIMATE); 0 for DISABLED, which this model does not cover.
[[nodiscard]] uint32_t CountCovered(std::span<const float, 6> triangle, uint32_t width, uint32_t height,
                                    VkConservativeRasterizationModeEXT mode, float grow = 0.0f) noexcept;

} // namespace FRG::Rasterizer