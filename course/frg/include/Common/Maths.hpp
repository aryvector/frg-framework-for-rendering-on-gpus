/**
 * @file    Maths.hpp
 * @brief   Vectors, matrices and the camera transforms, on glm (frg/third_party/glm, MIT licence). Shipped ready-made:
 *          no lesson writes it.
 * @details glm is the library most Vulkan code uses: glm::vec3, glm::mat4, glm::dot, glm::normalize... are written as in
 *          GLSL. Its own projection functions assume OpenGL's conventions; Vulkan's differ in two ways, and the two
 *          functions below build Vulkan's directly:
 *            * depth: Vulkan's clip space keeps z from 0 (near) to 1 (far); OpenGL's from -1 to 1.
 *            * y: Vulkan's framebuffer y grows downwards (Lesson 21), so a camera whose up is +y flips y in the projection.
 */
#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace FRG::Common
{

inline constexpr float kPi = 3.14159265358979323846f;

/// @brief  A perspective projection for Vulkan: vertical field of view @p fovYRadians, depth 0 at @p near, 1 at @p far,
///         +y up on the screen (the y flip included).
[[nodiscard]] inline glm::mat4 Perspective(float fovYRadians, float aspect, float near, float far)
{
    glm::mat4 m = glm::perspectiveRH_ZO(fovYRadians, aspect, near, far);
    m[1][1] = -m[1][1];
    return m;
}

/// @brief  An orthographic projection for Vulkan: the box [left, right] x [bottom, top] x [near, far] to clip space,
///         depth 0 at @p near, 1 at @p far, +y up on the screen.
[[nodiscard]] inline glm::mat4 Orthographic(float left, float right, float bottom, float top, float near, float far)
{
    glm::mat4 m = glm::orthoRH_ZO(left, right, bottom, top, near, far);
    m[1][1] = -m[1][1];
    return m;
}

/// @brief  The view matrix of a camera at @p eye looking at @p target, @p up roughly up (right-handed: it looks along -z).
[[nodiscard]] inline glm::mat4 LookAt(const glm::vec3& eye, const glm::vec3& target, const glm::vec3& up = {0.f, 1.f, 0.f})
{
    return glm::lookAtRH(eye, target, up);
}

} // namespace FRG::Common
