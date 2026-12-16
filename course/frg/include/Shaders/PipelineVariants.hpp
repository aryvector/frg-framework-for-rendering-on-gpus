/**
 * @file    PipelineVariants.hpp
 * @brief   How many pipelines a set of shader features really needs, and how
 *          to tell one compiled shader which variant it is.
 * @details Design discussion: lessons/99-pipeline-variants-and-permutations.html
 *
 *          A key is a bitmask: bit i set means feature i is on. Eight
 *          independent features are 256 keys, and every key is a pipeline to
 *          compile, cache and keep. Some keys contradict themselves and some
 *          are the same pipeline as another; this header finds both
 *          (Lesson 99, Steps 1 and 2).
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::Shaders
{

/// @brief One on/off shader feature and the rules that bind it to the others.
struct Feature final
{
    std::string name;
    uint32_t    needs{0u};      ///< Bits that must also be on when this one is. (Not "requires": a C++20 keyword.)
    uint32_t    excludes{0u};   ///< Bits that must be off when this one is on.
    uint32_t    onlyWith{0u};   ///< This bit changes nothing unless all of these are on. 0: always matters.
};

/**
 * @brief   Whether every rule holds for @p key.
 *
 * @par What must hold
 * False when @p key has a bit at or past the number of features; when a feature that is on has one of its @c needs off;
 * or when a feature that is on has one of its @c excludes on. True otherwise.
 *
 * @pre     At most 32 features, and each feature's masks name only bits of the features. Not checked: outside it
 *          IsValidKey and ExplainInvalid can disagree (Lesson 99, renders/explain99.out).
 */
[[nodiscard]] bool IsValidKey(const std::vector<Feature>& features, uint32_t key) noexcept;

/**
 * @brief   Why @p key is invalid, one sentence per broken rule. Empty when it is valid.
 *
 * @par What to say, in this order
 * - For each feature that is on, in the features' order, and for each other feature in that order:
 *   - one it needs that is off: "normal map needs tangents, which is off";
 *   - one it excludes that is on: "alpha test and alpha blend cannot both be on", the feature whose rule it is first.
 *     Two features that exclude each other both ways are one sentence, under the earlier of the two.
 * - Then each bit at or past the number of features, lowest first: "bit 9 names no feature; there are 8".
 */
[[nodiscard]] std::vector<std::string> ExplainInvalid(const std::vector<Feature>& features, uint32_t key);

/**
 * @brief   @p key with every bit that changes nothing cleared.
 *
 * @par What must hold
 * No bit is left on whose @c onlyWith bits are not all on: clearing one bit can make another irrelevant, a feature that
 * only matters with a feature that only matters with a third, so the clearing goes on until a pass over the bits clears
 * nothing.
 *
 * @details Two keys with the same canonical form compile to the same pipeline.
 */
[[nodiscard]] uint32_t Canonical(const std::vector<Feature>& features, uint32_t key) noexcept;

/// @brief How many of the 2^N keys obey every rule.
[[nodiscard]] uint64_t CountValid(const std::vector<Feature>& features);

/// @brief How many different pipelines the valid keys are: the number of different canonical forms among them.
[[nodiscard]] uint64_t CountDistinct(const std::vector<Feature>& features);

/**
 * @brief   The pipelines to build for the keys a scene uses: the valid ones only, canonical, each once, ascending.
 *
 * @details An invalid key gets no pipeline; ExplainInvalid says why. This, not every key there could be, is what a
 *          renderer compiles.
 */
[[nodiscard]] std::vector<uint32_t> VariantsToBuild(const std::vector<Feature>& features,
                                                    const std::vector<uint32_t>& used);

/**
 * @brief   The specialization data that tells one compiled shader which
 *          variant it is.
 *
 * @details In the shader, feature i is `layout(constant_id = i) const bool kFeature = false;`. A GLSL bool
 *          specialization constant is a SPIR-V boolean, and Vulkan requires its data to be the size of a VkBool32:
 *          four bytes (VUID-VkSpecializationMapEntry-constantID-00776).
 */
struct Specialization final
{
    std::vector<VkSpecializationMapEntry> entries;
    std::vector<VkBool32>                 data;

    /// @brief The VkSpecializationInfo for these entries and data (Lesson 21): it points into this object, so it is
    ///        valid while the object lives and is not moved.
    [[nodiscard]] VkSpecializationInfo Info() const noexcept;
};

/**
 * @brief   One constant per feature: constant_id i, at byte offset 4 * i, four bytes, holding bit i of @p key as
 *          VK_TRUE or VK_FALSE.
 *
 * @warning Measured with eight features, asked for tangents and fog (Lesson 99, Step 3). Ids numbered from 1: the shader
 *          saw alpha test and height fog, and the layer said nothing, since an id the shader does not declare is
 *          allowed and ignored. With a messenger that lets the call through (Lesson 99's measure99.cpp), C++ bools,
 *          one byte each, at offsets 0 to 7, each entry four bytes: the layer reported the three entries that reach
 *          past the eight bytes, and the shader saw normal map, alpha blend, shadows, soft shadows and
 *          height fog on as well.
 *          With a messenger that stops reported calls, as the tests' does, the layer stopped both bool packings
 *          and no pipeline was made (layer 1.4.357).
 */
[[nodiscard]] Specialization SpecializationFor(const std::vector<Feature>& features, uint32_t key);

} // namespace FRG::Shaders