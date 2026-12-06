/**
 * @file    Vertices.hpp
 * @brief   The vertex structures most apps draw with, and the layout a pipeline needs to read each. Shipped ready-made:
 *          no lesson writes it.
 * @details A pipeline must be told how a vertex's bytes are laid out (Lesson 21): the binding's stride, and each
 *          attribute's location, format and offset. Layout() says it once, beside the structure, so the two cannot
 *          drift apart:
 *              const VertexLayout layout = Vertex3D::Layout();
 *              builder.AddVertexBinding(0u, layout.stride);
 *              for (const auto& a : layout.attributes) builder.AddVertexAttribute(a.location, 0u, a.format, a.offset);
 */
#pragma once

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

#include <vulkan/vulkan_core.h>

namespace FRG::Common
{

/// One attribute of a vertex: the shader's location, the format of its bytes, and where in the vertex they start.
struct VertexAttribute final
{
    uint32_t location{0u};
    VkFormat format{VK_FORMAT_UNDEFINED};
    uint32_t offset{0u};
};

/// How one vertex structure is laid out: its size (the binding's stride) and its attributes.
struct VertexLayout final
{
    uint32_t                     stride{0u};
    std::vector<VertexAttribute> attributes;
};

/// A 2D position and a colour: location 0 vec2, location 1 vec3.
struct Vertex2DColour final
{
    glm::vec2 position{0.f};
    glm::vec3 colour{1.f};

    [[nodiscard]] static VertexLayout Layout()
    {
        return {sizeof(Vertex2DColour), {{0u, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex2DColour, position)},
                                         {1u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex2DColour, colour)}}};
    }
};

/// A 3D position, a normal and texture coordinates: locations 0 vec3, 1 vec3, 2 vec2.
struct Vertex3D final
{
    glm::vec3 position{0.f};
    glm::vec3 normal{0.f, 0.f, 1.f};
    glm::vec2 uv{0.f};

    [[nodiscard]] static VertexLayout Layout()
    {
        return {sizeof(Vertex3D), {{0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, position)},
                                   {1u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex3D, normal)},
                                   {2u, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex3D, uv)}}};
    }
};

static_assert(sizeof(Vertex2DColour) == 20u, "two floats and three, no padding");
static_assert(sizeof(Vertex3D) == 32u, "eight floats, no padding");

} // namespace FRG::Common
