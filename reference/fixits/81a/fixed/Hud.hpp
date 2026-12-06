// A colleague's statistics overlay: one statistics query a frame, asked for the vertex shader's and the compute shader's
// invocations, and the numbers the overlay shows from its values.
#pragma once

#include <Profiling/Queries.hpp>

#include <cstdint>
#include <vector>

inline constexpr VkQueryPipelineStatisticFlags kHudStatistics =
    VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;

// The compute shader's invocations, from one query's values.
inline uint64_t ComputeInvocations(const std::vector<uint64_t>& values)
{
    // Values come in the order of their bits, whatever the overlay is about: the compute bit is above the vertex one.
    return values[*FRG::Profiling::StatisticIndex(kHudStatistics, VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT)];
}

// The vertex shader's invocations, from one query's values.
inline uint64_t VertexInvocations(const std::vector<uint64_t>& values)
{
    return values[*FRG::Profiling::StatisticIndex(kHudStatistics, VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT)];
}
