/**
 * @file    Test92MeshletStats.cpp
 * @brief   Lesson 92. What a meshlet build costs: the vertices made more than once, the room left empty, the lanes idle.
 */
#include "GpuCanvas.hpp"
#include "Test92Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <MeshShading/MeshPipeline.hpp>
#include <MeshShading/MeshletStats.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <span>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::MeshShading;

TEST_SUITE("L92")
{

namespace
{
// A strip of quads, two triangles each: quad q has vertices 2q to 2q + 3.
std::vector<uint32_t> QuadStrip(uint32_t quads)
{
    std::vector<uint32_t> idx;
    for (uint32_t q = 0; q < quads; ++q)
    {
        const uint32_t a = 2u * q, b = a + 1u, c = a + 2u, d = a + 3u;
        idx.insert(idx.end(), {a, c, b, b, c, d});
    }
    return idx;
}

// Lesson 92's grid: (n + 1) x (n + 1) vertices, n x n quads, in rows or in tiles of 7 x 7 quads.
std::vector<uint32_t> GridIndices(uint32_t n, bool tiled)
{
    std::vector<uint32_t> idx;
    auto quad = [&](uint32_t x, uint32_t y) {
        const uint32_t a = y * (n + 1u) + x, b = a + 1u, c = a + n + 1u, d = c + 1u;
        idx.insert(idx.end(), {a, c, b, b, c, d});
    };
    const uint32_t step = tiled ? 7u : n;
    for (uint32_t ty = 0; ty < n; ty += tiled ? 7u : 1u)
        for (uint32_t tx = 0; tx < n; tx += step)
            for (uint32_t y = ty; y < std::min(ty + (tiled ? 7u : 1u), n); ++y)
                for (uint32_t x = tx; x < std::min(tx + step, n); ++x) quad(x, y);
    return idx;
}

// Cubes with hard edges: four vertices a face, each face two triangles of its own.
std::vector<uint32_t> Cubes(uint32_t count)
{
    std::vector<uint32_t> idx;
    for (uint32_t c = 0; c < count; ++c)
        for (uint32_t f = 0; f < 6u; ++f)
        {
            const uint32_t a = c * 24u + f * 4u;
            idx.insert(idx.end(), {a, a + 1u, a + 2u, a, a + 2u, a + 3u});
        }
    return idx;
}

bool Near(float a, float b) { return std::abs(a - b) < 1e-5f; }
} // namespace

FRG_TEST("A mesh in one meshlet: every vertex counted once, every triangle counted",
         "Four quads, 10 vertices and 8 triangles, fit one meshlet of 64 and 124: nothing is cut, so the meshlet holds "
         "each vertex once and makes each once.",
         "meshlets from the build's meshlets; triangles and emittedVertices summed over them; uniqueVertices the distinct "
         "entries of build.vertices.")
{
    const MeshletStats s = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 124u), 124u, 32u);
    CHECK(s.meshlets == 1u);
    CHECK(s.triangles == 8u);
    CHECK(s.uniqueVertices == 10u);
    CHECK(s.emittedVertices == 10u);
}

FRG_TEST("Cut in two, the vertices both halves use are made twice and counted once",
         "The same four quads cut at 4 triangles: two meshlets of 6 vertices, 2 of them in both. The mesh shaders make "
         "12 vertices; the mesh has 10. Counting build.vertices' entries for the mesh's vertices would give 12 as well, "
         "and hide the one cost this function is for.",
         "uniqueVertices from a set, or a sorted copy, of build.vertices; emittedVertices from the meshlets' counts.")
{
    const MeshletStats s = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 4u), 4u, 32u);
    CHECK(s.meshlets == 2u);
    CHECK(s.triangles == 8u);
    CHECK(s.emittedVertices == 12u);
    CHECK(s.uniqueVertices == 10u);
}

FRG_TEST("The grid's counts, in rows and in tiles, are the ones Lesson 92 measured",
         "Lesson 92, Steps 2 and 3: the 64 x 64 grid cut at 64 and 124 made 135 meshlets and 8582 vertices for its 4225 "
         "in rows, 92 meshlets and 5845 vertices in tiles of 7 x 7 quads. The counts depend only on the mesh and the "
         "cut, so they are the same on every GPU.",
         "The counts of Step 8, over every meshlet.")
{
    const MeshletStats rows = ComputeMeshletStats(BuildMeshlets(GridIndices(64u, false), 64u, 124u), 124u, 32u);
    CHECK(rows.meshlets == 135u);
    CHECK(rows.triangles == 8192u);
    CHECK(rows.uniqueVertices == 4225u);
    CHECK(rows.emittedVertices == 8582u);
    const MeshletStats tiles = ComputeMeshletStats(BuildMeshlets(GridIndices(64u, true), 64u, 124u), 124u, 32u);
    CHECK(tiles.meshlets == 92u);
    CHECK(tiles.triangles == 8192u);
    CHECK(tiles.uniqueVertices == 4225u);
    CHECK(tiles.emittedVertices == 5845u);
}

FRG_TEST("Duplication is the vertices made over the vertices in the mesh",
         "1 when nothing is cut; 12 over 10 for the strip cut in two; 8582 over 4225, 2.03, for the grid in rows, and "
         "5845 over 4225, 1.38, in tiles.",
         "emittedVertices over uniqueVertices, as floats.")
{
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 124u), 124u, 32u).duplication, 1.0f));
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 4u), 4u, 32u).duplication, 1.2f));
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(GridIndices(64u, false), 64u, 124u), 124u, 32u).duplication, 8582.0f / 4225.0f));
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(GridIndices(64u, true), 64u, 124u), 124u, 32u).duplication, 5845.0f / 4225.0f));
}

FRG_TEST("A cube fills a tenth of a meshlet's triangle room; 256 cut together, a quarter",
         "Lesson 92, Step 5: a cube's 12 triangles in a meshlet of 124 use 9.7 per cent of it. 256 cubes cut together "
         "make 96 meshlets: each meshlet's 64 vertices are used up by 32 triangles of cubes that share none, 25.8 per "
         "cent.",
         "triangles over meshlets times maxTriangles, as floats.")
{
    const MeshletStats one = ComputeMeshletStats(BuildMeshlets(Cubes(1u), 64u, 124u), 124u, 32u);
    CHECK(one.meshlets == 1u);
    CHECK(Near(one.triangleFill, 12.0f / 124.0f));
    const MeshletStats many = ComputeMeshletStats(BuildMeshlets(Cubes(256u), 64u, 124u), 124u, 32u);
    CHECK(many.meshlets == 96u);
    CHECK(Near(many.triangleFill, 3072.0f / (96.0f * 124.0f)));
    CHECK(Near(many.duplication, 1.0f));
}

FRG_TEST("Lanes are launched in whole passes, a meshlet at a time",
         "14 vertices on 32 invocations: one pass, 18 lanes idle, 14/32. 40 vertices: two passes, 40/64. Two meshlets of "
         "6 vertices each take a pass of their own: 12/64, not 12/32 as passes over the build's 12 vertices together "
         "would give. And vertexCount + threadsPerGroup - 1 can pass 32 bits: for 4294967295 invocations a workgroup, "
         "wrapped, a meshlet would take no lanes at all.",
         "For each meshlet, ceil(vertexCount / threadsPerGroup) * threadsPerGroup lanes, worked out in 64 bits, summed; "
         "emittedVertices over the sum.")
{
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(QuadStrip(6u), 64u, 124u), 124u, 32u).vertexLaneUse, 14.0f / 32.0f));
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(QuadStrip(19u), 64u, 124u), 124u, 32u).vertexLaneUse, 40.0f / 64.0f));
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 4u), 4u, 32u).vertexLaneUse, 12.0f / 64.0f));
    CHECK(Near(ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 4u), 4u, 4u).vertexLaneUse, 12.0f / 16.0f));
    const float huge = ComputeMeshletStats(BuildMeshlets(QuadStrip(4u), 64u, 124u), 124u, 0xFFFFFFFFu).vertexLaneUse;
    CHECK_MESSAGE(huge > 0.0f, "10 vertices on 4294967295 invocations: one pass, 10 of its lanes used, not 0");
}

FRG_TEST("On the GPU: one invocation a meshlet runs once a meshlet, makes the triangles counted, and draws the classic "
         "pipeline's pixels",
         "Lesson 92, Step 2: counted, not timed. A grid of 8 x 8 quads cut at 16 and 8, drawn by a vertex shader and by a "
         "mesh shader of one invocation a workgroup, inside pipeline-statistics queries: the mesh shader ran once for "
         "each of stats.meshlets, it made stats.triangles triangles (a generated-primitives query: a statistics query "
         "counting clipping must not be active during a mesh draw, VUID 07076), and every pixel is the classic draw's.",
         "stats.meshlets workgroups launched; the queries need the pipelineStatisticsQuery and meshShaderQueries "
         "features.")
{
    FRG_REQUIRE_GPU();
    MeshSupport support;
    std::string missing;   // what the GPU lacks, named, so a skip says which
    {
        FRG::Test::Gpu probe = FRG::Test::MakeGpu();
        support = QueryMeshSupport(probe.device.PhysicalHandle());
        VkPhysicalDeviceMeshShaderFeaturesEXT mf{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, support.extension ? &mf : nullptr};
        vkGetPhysicalDeviceFeatures2(probe.device.PhysicalHandle(), &f2);
        if (!support.extension)
            missing = "VK_EXT_mesh_shader";
        else if (!support.meshShader)
            missing = "VK_EXT_mesh_shader's meshShader feature";
        else
        {
            if (!f2.features.pipelineStatisticsQuery)
                missing = "the pipelineStatisticsQuery feature";
            if (!mf.meshShaderQueries)
                missing += std::string(missing.empty() ? "" : " and ") + "VK_EXT_mesh_shader's meshShaderQueries feature";
        }
    }
    FRG_REQUIRE_GPU_SUPPORT(missing.empty(), "the GPU lacks " + missing);
    const FRG::Test::ValidationWatch watch;
    {
        const uint32_t n = 8u;
        std::vector<float> xyz;
        for (uint32_t y = 0; y <= n; ++y)
            for (uint32_t x = 0; x <= n; ++x)
                xyz.insert(xyz.end(), {-0.9f + 1.8f * float(x) / float(n), -0.9f + 1.8f * float(y) / float(n), 0.0f});
        const std::vector<uint32_t> indices = GridIndices(n, false);
        const MeshletBuild build = BuildMeshlets(indices, 16u, 8u);
        const MeshletStats stats = ComputeMeshletStats(build, 8u, 1u);
        REQUIRE(stats.meshlets > 1u);
        // Checked before anything is launched: the mesh shader reads the record of each workgroup it is given, and a
        // count past the records, or a build whose ranges pass its arrays, would read past the buffers.
        REQUIRE_MESSAGE(stats.meshlets == build.meshlets.size(),
                        "stats.meshlets is " << stats.meshlets << ", the build has " << build.meshlets.size() << " meshlets");
        REQUIRE_MESSAGE(ValidateMeshlets(build, indices, (n + 1u) * (n + 1u), 16u, 8u).empty(),
                        "your Lesson 91 BuildMeshlets or ValidateMeshlets: the cut of the grid is not clean");

        const std::vector<uint32_t> mesh(std::begin(test92::k_grid_mesh), std::end(test92::k_grid_mesh));
        static VkPhysicalDeviceFeatures2 core{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        core.features.pipelineStatisticsQuery = VK_TRUE;
        static VkPhysicalDeviceMeshShaderFeaturesEXT features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        features.meshShader = VK_TRUE;
        features.meshShaderQueries = VK_TRUE;
        static VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.maintenance4 = NeedsMaintenance4(mesh) ? VK_TRUE : VK_FALSE;
        FRG::Test::CanvasOptions o;
        o.tweak = [](DeviceBuilder& b) {
            b.AddRequiredExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME).AddExtensionStruct(&core).AddExtensionStruct(&features)
                .AddExtensionStruct(&v13);
        };
        auto canvas = FRG::Test::MakeCanvas(o);
        Device& device = canvas->gpu.device;

        // The classic draw: the grid's vertices and indices.
        Buffer vertices = FRG::Test::VertexBuffer(*canvas, xyz);
        auto ib = BufferBuilder().SetSize(indices.size() * 4u).AddUsage(VK_BUFFER_USAGE_INDEX_BUFFER_BIT).SetMemory(MemoryUsage::HostVisible)
                      .Build(device, *canvas->allocator);
        REQUIRE(ib);
        std::memcpy(ib->MappedData(), indices.data(), indices.size() * 4u);
        auto classic = GraphicsPipelineBuilder()
                           .AddShader(std::span<const uint32_t>(test92::k_grid_vert), ShaderStage::Vertex)
                           .AddShader(std::span<const uint32_t>(test92::k_grid_frag), ShaderStage::Fragment)
                           .AddVertexBinding(0u, 12u)
                           .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
                           .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
                           .SetCullMode(CullMode::None)
                           .Build(device);
        REQUIRE_MESSAGE(classic, "Build failed: " << (classic ? "" : classic.GetError().Detail()));

        // The mesh draw: the build's meshlets, its vertex list, its triangles' bytes, and the positions.
        std::vector<uint32_t> records;
        for (const Meshlet& m : build.meshlets) records.insert(records.end(), {m.vertexOffset, m.vertexCount, m.triangleOffset, m.triangleCount});
        std::vector<uint8_t> bytes = build.triangles;
        bytes.resize((bytes.size() + 3u) / 4u * 4u, 0u);
        const std::pair<const void*, size_t> data[4] = {{records.data(), records.size() * 4u},
                                                        {xyz.data(), xyz.size() * 4u},
                                                        {build.vertices.data(), build.vertices.size() * 4u},
                                                        {bytes.data(), bytes.size()}};
        std::vector<Buffer> storage;
        for (const auto& [p, size] : data)
        {
            auto b = BufferBuilder().SetSize(size).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT).SetMemory(MemoryUsage::HostVisible)
                         .Build(device, *canvas->allocator);
            REQUIRE(b);
            std::memcpy(b->MappedData(), p, size);
            storage.push_back(std::move(b).Value());
        }
        DescriptorSetLayoutBuilder lb;
        for (uint32_t k = 0; k < 4u; ++k) lb.AddBinding(k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_MESH_BIT_EXT);
        auto layout = lb.Build(device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4u).Build(device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter writer;
        for (uint32_t k = 0; k < 4u; ++k) writer.WriteBuffer(k, storage[k].Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        writer.Update(device, *set);
        auto meshlets = GraphicsPipelineBuilder()
                            .AddShader(std::span<const uint32_t>(mesh), ShaderStage::Mesh)
                            .AddShader(std::span<const uint32_t>(test92::k_grid_frag), ShaderStage::Fragment)
                            .AddDescriptorSetLayout(*layout)
                            .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
                            .SetCullMode(CullMode::None)
                            .Build(device);
        REQUIRE_MESSAGE(meshlets, "Build failed: " << (meshlets ? "" : meshlets.GetError().Detail()));
        const auto drawMesh = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(vkGetDeviceProcAddr(device.Handle(), "vkCmdDrawMeshTasksEXT"));
        REQUIRE(drawMesh != nullptr);

        // One query each; reset before the draw, outside the rendering. The mesh draw's statistics leave the clipping
        // count out: a statistics query counting clipping must not be active during a mesh draw (VUID-vkCmdDrawMeshTasksEXT-
        // pipelineStatistics-07076; layer 1.4.357 reports it: Lesson 92, renders/vuid07076.out). Its triangles come from a third query,
        // VK_QUERY_TYPE_MESH_PRIMITIVES_GENERATED_EXT, which the meshShaderQueries feature allows.
        const VkQueryPipelineStatisticFlags kClassic =
            VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT | VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;
        const VkQueryPipelineStatisticFlags kMesh =
            VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_MESH_SHADER_INVOCATIONS_BIT_EXT;
        VkQueryPool pools[3]{};
        for (int k = 0; k < 3; ++k)
        {
            VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
            qi.queryType = k == 2 ? VK_QUERY_TYPE_MESH_PRIMITIVES_GENERATED_EXT : VK_QUERY_TYPE_PIPELINE_STATISTICS;
            qi.queryCount = 1u;
            qi.pipelineStatistics = k == 0 ? kClassic : k == 1 ? kMesh : 0u;
            REQUIRE(vkCreateQueryPool(device.Handle(), &qi, nullptr, &pools[k]) == VK_SUCCESS);
        }
        auto reset = ImmediateSubmit(device, *canvas->pool, [&](VkCommandBuffer cb) {
            for (VkQueryPool p : pools) vkCmdResetQueryPool(cb, p, 0u, 1u);
        });
        REQUIRE(reset);
        const std::vector<uint32_t> a = FRG::Test::Draw(*canvas, *classic, [&](VkCommandBuffer cb) {
            const VkDeviceSize zero = 0u;
            const VkBuffer vb = vertices.Handle();
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            vkCmdBindIndexBuffer(cb, ib->Handle(), 0u, VK_INDEX_TYPE_UINT32);
            vkCmdBeginQuery(cb, pools[0], 0u, 0u);
            vkCmdDrawIndexed(cb, uint32_t(indices.size()), 1u, 0u, 0, 0u);
            vkCmdEndQuery(cb, pools[0], 0u);
        });
        const std::vector<uint32_t> b = FRG::Test::Draw(*canvas, *meshlets, [&](VkCommandBuffer cb) {
            const VkDescriptorSet s = *set;
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, meshlets->Layout(), 0u, 1u, &s, 0u, nullptr);
            vkCmdBeginQuery(cb, pools[1], 0u, 0u);
            vkCmdBeginQuery(cb, pools[2], 0u, 0u);
            drawMesh(cb, stats.meshlets, 1u, 1u);
            vkCmdEndQuery(cb, pools[2], 0u);
            vkCmdEndQuery(cb, pools[1], 0u);
        });
        uint64_t classicStats[2]{}, meshStats[2]{}, made = 0u;
        REQUIRE(vkGetQueryPoolResults(device.Handle(), pools[0], 0u, 1u, sizeof classicStats, classicStats, sizeof classicStats,
                                      VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) == VK_SUCCESS);
        REQUIRE(vkGetQueryPoolResults(device.Handle(), pools[1], 0u, 1u, sizeof meshStats, meshStats, sizeof meshStats,
                                      VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) == VK_SUCCESS);
        REQUIRE(vkGetQueryPoolResults(device.Handle(), pools[2], 0u, 1u, sizeof made, &made, sizeof made,
                                      VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) == VK_SUCCESS);
        for (VkQueryPool p : pools) vkDestroyQueryPool(device.Handle(), p, nullptr);
        // Results in the order of the bits: the classic's clipping primitives, then fragment invocations; the mesh draw's
        // fragment invocations, then the mesh shader's.
        CHECK_MESSAGE(meshStats[1] == stats.meshlets, "the mesh shader ran " << meshStats[1] << " times for " << stats.meshlets << " meshlets");
        CHECK_MESSAGE(made == stats.triangles, "the mesh shaders made " << made << " triangles; the stats count " << stats.triangles);
        CHECK(classicStats[0] >= stats.triangles);
        CHECK(meshStats[0] == classicStats[1]);
        size_t unlike = 0u;
        for (size_t i = 0; i < a.size(); ++i) unlike += a[i] != b[i] ? 1u : 0u;
        CHECK_MESSAGE(unlike == 0u, unlike << " pixels of 256 differ between the two draws");
        CHECK(FRG::Test::At(a, 8u, 8u) != FRG::Test::Rgba(0u, 0u, 0u));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// Last in the lesson: without its guard, the lane count divides by 0 here, and TestEngine reports this test as CRASHED.
FRG_TEST("An empty build, an empty meshlet, no triangle room or no invocations give 0, not a division by 0",
         "Each ratio has a divisor that can be 0: no vertices, a limit of 0 triangles, 0 invocations; and a meshlet that "
         "holds nothing has no vertices either. 0 over 0 as floats is not a number, and a lane count divided by 0 as "
         "integers crashes this test: if it crashed, that is where to look.",
         "Each ratio computed only when its divisor is above 0; the lane count only when threadsPerGroup is.")
{
    const MeshletStats e = ComputeMeshletStats(MeshletBuild{}, 124u, 32u);
    CHECK(e.meshlets == 0u);
    CHECK(e.uniqueVertices == 0u);
    CHECK(Near(e.duplication, 0.0f));
    CHECK(Near(e.triangleFill, 0.0f));
    CHECK(Near(e.vertexLaneUse, 0.0f));
    const MeshletBuild b = BuildMeshlets(QuadStrip(4u), 64u, 124u);
    const MeshletStats noRoom = ComputeMeshletStats(b, 0u, 32u);
    CHECK(noRoom.triangles == 8u);
    CHECK(Near(noRoom.triangleFill, 0.0f));
    const MeshletStats noLanes = ComputeMeshletStats(b, 124u, 0u);
    CHECK(noLanes.emittedVertices == 10u);
    CHECK(Near(noLanes.vertexLaneUse, 0.0f));
    CHECK(Near(noLanes.duplication, 1.0f));
    MeshletBuild hollow;   // one meshlet holding nothing, as a broken cutter could leave
    hollow.meshlets.push_back(Meshlet{});
    const MeshletStats h = ComputeMeshletStats(hollow, 124u, 32u);
    CHECK(h.meshlets == 1u);
    CHECK(Near(h.duplication, 0.0f));
    CHECK(Near(h.triangleFill, 0.0f));
    CHECK(Near(h.vertexLaneUse, 0.0f));
}

} // TEST_SUITE
