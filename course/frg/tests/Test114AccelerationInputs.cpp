// Lesson 114 — Acceleration structure basics
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test114Spirv.hpp"
#include <RayTracing/AccelerationInputs.hpp>
#include <Resources/Buffer.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>

#include <array>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::RayTracing;

namespace
{
TriangleMeshDesc Quad()   // 4 vertices, 2 triangles
{
    TriangleMeshDesc m;
    m.vertexAddress = 0x10000u; m.vertexCount = 4u; m.vertexStride = 12u;
    m.indexAddress = 0x20000u; m.indexCount = 6u;
    return m;
}
// Column-major: a rotation of 90 degrees about z, then a move to (5, 6, 7).
std::array<float, 16> TurnAndMove()
{
    return {0.f, 1.f, 0.f, 0.f,   -1.f, 0.f, 0.f, 0.f,   0.f, 0.f, 1.f, 0.f,   5.f, 6.f, 7.f, 1.f};
}
} // namespace

TEST_SUITE("L114") {

FRG_TEST("maxVertex is the vertex count minus one",
         "The specification (1.3.275): maxVertex 'is the highest index of a vertex that will be addressed'; later "
         "versions: the number of vertices minus one. Four vertices, maxVertex 3; the count, 4, promises a vertex the "
         "buffer does not have, and validation layer 1.4.357 reported nothing (Lesson 114, Step 4). A mesh with no "
         "vertices gives 0, not the 4,294,967,295 that 0 - 1 wraps to.",
         "vertexCount - 1, and 0 when vertexCount is 0.")
{
    CHECK(DescribeTriangles(Quad()).geometry.geometry.triangles.maxVertex == 3u);
    TriangleMeshDesc m = Quad(); m.vertexCount = 0u;
    CHECK(DescribeTriangles(m).geometry.geometry.triangles.maxVertex == 0u);
}

FRG_TEST("primitiveCount counts triangles, not indices",
         "Six indices are two triangles; a count of 6 builds four more from indices past the mesh's. Measured on the arrow "
         "(Lesson 114, Step 4): 9 for 3 asked for nearly three times the memory, and validation layer 1.4.357 reported "
         "nothing.",
         "indexCount / 3.")
{
    CHECK(DescribeTriangles(Quad()).range.primitiveCount == 2u);
    TriangleMeshDesc m = Quad(); m.indexCount = 9u;
    CHECK(DescribeTriangles(m).range.primitiveCount == 3u);
}

FRG_TEST("The geometry says what it is and where its data lives",
         "Triangles, with the given vertex format, stride, addresses and index type. A wrong stride reads every vertex "
         "after the first from the wrong place; the range's offsets stay 0, so the build starts at the buffers' start.",
         "Copy each field of the mesh into the triangles data; leave the range's offsets and firstVertex at 0.")
{
    TriangleMeshDesc m = Quad(); m.indexType = VK_INDEX_TYPE_UINT16; m.vertexStride = 16u;
    m.vertexFormat = VK_FORMAT_R32G32B32A32_SFLOAT;
    const auto g = DescribeTriangles(m);
    CHECK(g.geometry.sType == VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR);
    CHECK(g.geometry.geometryType == VK_GEOMETRY_TYPE_TRIANGLES_KHR);
    const auto& t = g.geometry.geometry.triangles;
    CHECK(t.sType == VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR);
    CHECK(t.vertexFormat == VK_FORMAT_R32G32B32A32_SFLOAT);
    CHECK(t.vertexStride == 16u);
    CHECK(t.vertexData.deviceAddress == 0x10000u);
    CHECK(t.indexData.deviceAddress == 0x20000u);
    CHECK(t.indexType == VK_INDEX_TYPE_UINT16);
    CHECK(t.transformData.deviceAddress == 0u);
    CHECK(t.pNext == nullptr);
    CHECK(g.range.primitiveOffset == 0u);
    CHECK(g.range.firstVertex == 0u);
    CHECK(g.range.transformOffset == 0u);
}

FRG_TEST("An opaque mesh is marked opaque",
         "Opaque geometry lets a ray skip any-hit shaders entirely. Left unmarked, every hit on it runs one: correct and "
         "slower.",
         "VK_GEOMETRY_OPAQUE_BIT_KHR when mesh.opaque, no flag otherwise.")
{
    CHECK(DescribeTriangles(Quad()).geometry.flags == VK_GEOMETRY_OPAQUE_BIT_KHR);
    TriangleMeshDesc m = Quad(); m.opaque = false;
    CHECK(DescribeTriangles(m).geometry.flags == 0u);
}

FRG_TEST("Meshes that cannot be triangles are reported",
         "Seven indices are not a whole number of triangles; a stride of 8 is shorter than a 12-byte position; no "
         "vertices, or a zero address, is no mesh at all; a mesh without 16- or 32-bit indices is not the indexed mesh "
         "these counts describe. Each sentence names what is wrong, with its number.",
         "One sentence per broken rule, as the header gives them.")
{
    using V = std::vector<std::string>;
    TriangleMeshDesc a = Quad(); a.indexCount = 7u;
    TriangleMeshDesc b = Quad(); b.vertexStride = 8u;
    TriangleMeshDesc c = Quad(); c.vertexCount = 0u;
    TriangleMeshDesc d = Quad(); d.indexAddress = 0u;
    TriangleMeshDesc e = Quad(); e.vertexAddress = 0u;
    TriangleMeshDesc f = Quad(); f.indexType = VK_INDEX_TYPE_NONE_KHR;
    CHECK(ValidateTriangles(a) == V{"the index count 7 is not a multiple of three"});
    CHECK(ValidateTriangles(b) == V{"the stride 8 is shorter than one vertex, 12 bytes"});
    CHECK(ValidateTriangles(c) == V{"the mesh has no vertices"});
    CHECK(ValidateTriangles(d) == V{"the index address is zero"});
    CHECK(ValidateTriangles(e) == V{"the vertex address is zero"});
    CHECK(ValidateTriangles(f) == V{"the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32"});
    CHECK(ValidateTriangles(Quad()).empty());
}

FRG_TEST("Every problem is said, in the header's order",
         "A mesh with three faults says three things, and they are fixed at once, not one run at a time.",
         "Check every rule; never return at the first.")
{
    TriangleMeshDesc m;
    m.vertexStride = 4u; m.indexCount = 5u; m.indexType = VK_INDEX_TYPE_UINT8_EXT;
    const std::vector<std::string> want = {"the mesh has no vertices", "the index count 5 is not a multiple of three",
                                           "the stride 4 is shorter than one vertex, 12 bytes", "the vertex address is zero",
                                           "the index address is zero",
                                           "the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32"};
    CHECK(ValidateTriangles(m) == want);
}

FRG_TEST("A stride is checked only for the format whose size is known",
         "The 12-byte rule is VK_FORMAT_R32G32B32_SFLOAT's; an R32G32_SFLOAT vertex is 8 bytes, and a stride of 8 is "
         "right for it. 16-bit indices are as good as 32-bit ones.",
         "Compare the stride with 12 only when the format is VK_FORMAT_R32G32B32_SFLOAT.")
{
    TriangleMeshDesc m = Quad(); m.vertexFormat = VK_FORMAT_R32G32_SFLOAT; m.vertexStride = 8u;
    CHECK(ValidateTriangles(m).empty());
    m = Quad(); m.vertexStride = 12u; m.indexType = VK_INDEX_TYPE_UINT16;
    CHECK(ValidateTriangles(m).empty());
}

FRG_TEST("The transform keeps its translation",
         "In column-major storage the translation is the fourth column, floats 12 to 14. Copying the first twelve floats "
         "never touches them: measured, all three instances at the centre (Lesson 114, Step 3).",
         "matrix[r][3] = columnMajor[12 + r].")
{
    const VkTransformMatrixKHR t = ToTransformMatrix(TurnAndMove());
    CHECK(t.matrix[0][3] == 5.f);
    CHECK(t.matrix[1][3] == 6.f);
    CHECK(t.matrix[2][3] == 7.f);
}

FRG_TEST("The transform turns the right way",
         "A 90-degree turn about z sends x to y. Transposed, it sends x to -y: the instance turns the other way. "
         "Row-major means matrix[r][c] is row r, column c.",
         "matrix[r][c] = columnMajor[c * 4 + r].")
{
    const VkTransformMatrixKHR t = ToTransformMatrix(TurnAndMove());
    const float want[3][4] = {{0.f, -1.f, 0.f, 5.f}, {1.f, 0.f, 0.f, 6.f}, {0.f, 0.f, 1.f, 7.f}};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c) CHECK_MESSAGE(t.matrix[r][c] == want[r][c], "matrix[" << r << "][" << c << "] is " << t.matrix[r][c]);
}

FRG_TEST("An instance packs its fields and points at its BLAS",
         "Custom index, mask, binding table offset and flags share two 32-bit words; the BLAS is referenced by its "
         "device address; the transform is converted as ToTransformMatrix converts it.",
         "Fill the bitfields and accelerationStructureReference; the transform through ToTransformMatrix.")
{
    AsInstanceDesc d; d.transform = TurnAndMove(); d.customIndex = 42u; d.mask = 0x0Fu; d.sbtOffset = 3u; d.blas = 0xABC00u;
    d.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    const auto i = MakeInstance(d);
    REQUIRE(i.has_value());
    CHECK(i->instanceCustomIndex == 42u);
    CHECK(i->mask == 0x0Fu);
    CHECK(i->instanceShaderBindingTableRecordOffset == 3u);
    CHECK(i->flags == VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR);
    CHECK(i->accelerationStructureReference == 0xABC00u);
    CHECK(i->transform.matrix[0][3] == 5.f);
    CHECK(i->transform.matrix[0][1] == -1.f);
}

FRG_TEST("A custom index or offset that does not fit in 24 bits is refused",
         "16,777,216 is one past the largest 24-bit value. A bitfield keeps its low 24 bits, zero: measured, the third "
         "instance reported as the first, and nothing said so (Lesson 114, Step 5).",
         "Return nothing when customIndex or sbtOffset is 2^24 or more.")
{
    AsInstanceDesc d; d.blas = 0x1000u; d.customIndex = 1u << 24;
    CHECK_FALSE(MakeInstance(d).has_value());
    d.customIndex = (1u << 24) - 1u;
    REQUIRE(MakeInstance(d).has_value());
    CHECK(MakeInstance(d)->instanceCustomIndex == (1u << 24) - 1u);
    d.sbtOffset = 1u << 24;
    CHECK_FALSE(MakeInstance(d).has_value());
    d.sbtOffset = (1u << 24) - 1u;
    CHECK(MakeInstance(d).has_value());
}

FRG_TEST("Flags that do not fit in 8 bits are refused",
         "The instance's flags field is 8 bits. A flag past them would be dropped by the bitfield, and the instance "
         "built without it.",
         "Return nothing when flags is above 0xFF.")
{
    AsInstanceDesc d; d.blas = 0x1000u; d.flags = 0x100u;
    CHECK_FALSE(MakeInstance(d).has_value());
    d.flags = 0xFFu;
    REQUIRE(MakeInstance(d).has_value());
    CHECK(MakeInstance(d)->flags == 0xFFu);
}

FRG_TEST("An instance without a BLAS is refused",
         "The specification calls an instance whose reference is 0 inactive: no ray hits it. The engine refuses it, "
         "because a 0 here is far more often a BLAS never built than a choice, and the object would vanish silently.",
         "Return nothing when blas is 0.")
{
    AsInstanceDesc d; d.customIndex = 1u;
    CHECK_FALSE(MakeInstance(d).has_value());
}

FRG_TEST("Scratch is aligned up, not down, and exact multiples stay",
         "Scratch memory's address must be a multiple of the device's minAccelerationStructureScratchOffsetAlignment: 8 "
         "on the course's GPU, up to 256 elsewhere. Measured 4 bytes past, validation layer 1.4.357 reported "
         "VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03710. Rounding down would overlap what lies before.",
         "(value + alignment - 1) & ~(alignment - 1).")
{
    CHECK(AlignUp(0u, 128u) == 0u);
    CHECK(AlignUp(1u, 128u) == 128u);
    CHECK(AlignUp(128u, 128u) == 128u);
    CHECK(AlignUp(129u, 128u) == 256u);
    CHECK(AlignUp(1000u, 8u) == 1000u);
    CHECK(AlignUp(1001u, 8u) == 1008u);
    CHECK(AlignUp(5u, 1u) == 5u);
}

FRG_TEST("AlignUp gives the same answer wherever it is evaluated",
         "It is declared constexpr, and C++ requires your definition to match, so once it exists it can size a static "
         "buffer or appear in a static_assert. A static_assert here would stop every lesson's tests from compiling until "
         "this function is written, so the value is checked at run time, and the declaration guarantees the rest.",
         "Define it in the header, below the marker, marked constexpr.")
{
    CHECK(AlignUp(300u, 256u) == 512u);
    CHECK(AlignUp(512u, 256u) == 512u);
    CHECK(AlignUp(0x10000000001ull, 0x100u) == 0x10000000100ull);
}

// ------------------------------------------------------------------ the inputs on the GPU, judged by the rays they trace

namespace {
struct RqFeatures
{
    VkPhysicalDeviceAccelerationStructureFeaturesKHR as{};
    VkPhysicalDeviceRayQueryFeaturesKHR rq{};
    RqFeatures()
    {
        as.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR; as.accelerationStructure = VK_TRUE;
        rq.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR; rq.rayQuery = VK_TRUE;
    }
};
// Whether any device offers the three extensions a ray query needs, asked with plain Vulkan.
bool RayQueriesOffered()
{
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO; info.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS) return false;
    uint32_t n = 0u;
    vkEnumeratePhysicalDevices(instance, &n, nullptr);
    std::vector<VkPhysicalDevice> devices(n);
    vkEnumeratePhysicalDevices(instance, &n, devices.data());
    bool any = false;
    for (VkPhysicalDevice d : devices)
    {
        uint32_t e = 0u;
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, nullptr);
        std::vector<VkExtensionProperties> exts(e);
        vkEnumerateDeviceExtensionProperties(d, nullptr, &e, exts.data());
        int found = 0;
        for (const auto& x : exts)
            for (const char* want : {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME,
                                     VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME})
                found += std::strcmp(x.extensionName, want) == 0;
        any = any || found == 3;
    }
    vkDestroyInstance(instance, nullptr);
    return any;
}
// Column-major 4x4: a turn of deg degrees about z, then a move to (x, y, 0).
std::array<float, 16> Turn(float deg, float x, float y)
{
    const float r = deg * 3.14159265358979f / 180.f, c = std::cos(r), s = std::sin(r);
    return {c, s, 0.f, 0.f, -s, c, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, x, y, 0.f, 1.f};
}
} // namespace

FRG_TEST("On the GPU: the arrow placed three times, each copy where its transform puts it",
         "Lesson 114's scene: the arrow in a BLAS, three instances in a TLAS, one ray per pixel by ray query. Each "
         "instance must be hit where its transform moves it, the second pointing up as its 90-degree turn says, and no "
         "instance at the centre, where all three were measured with the transforms copied as they lie.",
         "A failed REQUIRE before the builds names a value the driver would have read wrongly: the counts or addresses "
         "(DescribeTriangles), the scratch address (AlignUp) or the BLAS reference (MakeInstance); it stops the test "
         "before the driver sees it. A pixel the wrong instance's means a transform converted wrongly "
         "(ToTransformMatrix) or a custom index packed wrongly (MakeInstance).")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RayQueriesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_query or VK_KHR_deferred_host_operations");
    const FRG::Test::ValidationWatch watch;
    {
        RqFeatures f;
        auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) {
            b.SetComputeRequired(true).SetBufferDeviceAddress(true)
             .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
             .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME).AddExtensionStruct(&f.as).AddExtensionStruct(&f.rq);
        }, true);
        const VkDevice d = kit->gpu.device.Handle();
        auto P = [&](const char* n) { return vkGetDeviceProcAddr(d, n); };
        auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(P("vkGetAccelerationStructureBuildSizesKHR"));
        auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(P("vkCreateAccelerationStructureKHR"));
        auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(P("vkDestroyAccelerationStructureKHR"));
        auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(P("vkCmdBuildAccelerationStructuresKHR"));
        auto asAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(P("vkGetAccelerationStructureDeviceAddressKHR"));
        REQUIRE((getSizes && createAs && destroyAs && buildAs && asAddress));
        VkPhysicalDeviceAccelerationStructurePropertiesKHR ap{};
        ap.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
        VkPhysicalDeviceProperties2 p2{};
        p2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2; p2.pNext = &ap;
        vkGetPhysicalDeviceProperties2(kit->gpu.device.PhysicalHandle(), &p2);
        const VkDeviceSize align = ap.minAccelerationStructureScratchOffsetAlignment;

        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        std::vector<Buffer> keep;
        keep.reserve(16);
        std::vector<VkAccelerationStructureKHR> structures;
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> Buffer& {
            keep.push_back(FRG::Test::MakeBuffer(*kit, size, usage, MemoryUsage::HostVisible));
            if (data) std::memcpy(keep.back().MappedData(), data, size_t(size));
            return keep.back();
        };
        auto build = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& g,
                         const VkAccelerationStructureBuildRangeInfoKHR& range) {
            VkAccelerationStructureBuildGeometryInfoKHR info{};
            info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR; info.type = type;
            info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; info.geometryCount = 1u; info.pGeometries = &g;
            VkAccelerationStructureBuildSizesInfoKHR sz{};
            sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &range.primitiveCount, &sz);
            Buffer& storage = hostBuffer(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
            Buffer& scratch = hostBuffer(sz.buildScratchSize + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr);
            // AlignUp's answer, checked before the build writes there: a multiple of the alignment, and moved up by less
            // than one alignment, so inside this buffer, made one alignment larger than the build asked.
            const VkDeviceAddress base = *scratch.DeviceAddress();
            info.scratchData.deviceAddress = AlignUp(base, align);
            REQUIRE(info.scratchData.deviceAddress % align == 0u);
            REQUIRE(info.scratchData.deviceAddress >= base);
            REQUIRE(info.scratchData.deviceAddress - base < align);
            VkAccelerationStructureCreateInfoKHR ci{};
            ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage.Handle(); ci.size = sz.accelerationStructureSize; ci.type = type;
            VkAccelerationStructureKHR as = VK_NULL_HANDLE;
            REQUIRE(createAs(d, &ci, nullptr, &as) == VK_SUCCESS);
            structures.push_back(as);
            info.dstAccelerationStructure = as;
            const auto* ranges = &range;
            FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
                buildAs(c, 1u, &info, &ranges);
                VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
                mb.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR; mb.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
                vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                     VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
            });
            VkAccelerationStructureDeviceAddressInfoKHR ai{};
            ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = as;
            return asAddress(d, &ai);
        };

        // The arrow, pointing along +x: 7 vertices, 9 indices, 3 triangles.
        const float vertices[] = {-0.25f, -0.18f, 0.f, 0.30f, 0.f, 0.f, -0.25f, 0.18f, 0.f, -0.25f, -0.06f, 0.f,
                                  -0.25f, 0.06f, 0.f, -0.45f, -0.06f, 0.f, -0.45f, 0.06f, 0.f};
        const uint32_t indices[] = {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u};
        Buffer& vb = hostBuffer(sizeof vertices, input, vertices);
        Buffer& ib = hostBuffer(sizeof indices, input, indices);
        TriangleMeshDesc mesh;
        mesh.vertexAddress = *vb.DeviceAddress(); mesh.vertexCount = 7u; mesh.vertexStride = 12u;
        mesh.indexAddress = *ib.DeviceAddress(); mesh.indexCount = 9u;
        REQUIRE(ValidateTriangles(mesh).empty());
        const BlasGeometry bg = DescribeTriangles(mesh);
        // What the driver will read, checked first: a wrong count or address fails here, not inside the driver.
        REQUIRE(bg.range.primitiveCount == 3u);
        REQUIRE(bg.geometry.geometry.triangles.maxVertex == 6u);
        REQUIRE(bg.geometry.geometry.triangles.vertexData.deviceAddress == mesh.vertexAddress);
        REQUIRE(bg.geometry.geometry.triangles.indexData.deviceAddress == mesh.indexAddress);
        const VkDeviceAddress blas = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg.geometry, bg.range);

        const std::array<std::array<float, 16>, 3> transforms = {Turn(0.f, -0.45f, 0.45f), Turn(90.f, 0.45f, 0.40f), Turn(225.f, 0.f, -0.45f)};
        std::array<VkAccelerationStructureInstanceKHR, 3> instances{};
        for (uint32_t k = 0; k < 3u; ++k)
        {
            AsInstanceDesc id; id.transform = transforms[k]; id.customIndex = k; id.blas = blas;
            const auto made = MakeInstance(id);
            REQUIRE(made);
            REQUIRE(made->accelerationStructureReference == blas);
            instances[k] = *made;
        }
        Buffer& ibuf = hostBuffer(sizeof instances, input, instances.data());
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *ibuf.DeviceAddress();
        (void)build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, VkAccelerationStructureBuildRangeInfoKHR{3u, 0u, 0u, 0u});

        // The trace: 64 x 64 rays, one invocation each.
        Buffer out = FRG::Test::MakeBuffer(*kit, 64u * 64u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(kit->gpu.device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(kit->gpu.device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteAccelerationStructure(0u, structures.back())
            .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(kit->gpu.device, *set);
        {
            const FRG::Test::RawCompute trace(d, std::span<const uint32_t>(test114::k_trace_comp), layout->Handle());
            trace.Dispatch(*kit, *set, 64u);
        }
        const std::vector<uint32_t> hit = FRG::Test::Words(out, 64u * 64u);
        auto at = [&](uint32_t x, uint32_t y) { return int(hit[y * 64u + x]) - 1; };   // the instance, or -1 for none
        CHECK_MESSAGE(at(13u, 17u) == 0, "pixel (13, 17), on the first instance, upper left: " << at(13u, 17u));
        CHECK_MESSAGE(at(46u, 23u) == 1, "pixel (46, 23), on the second instance, upper right: " << at(46u, 23u));
        CHECK_MESSAGE(at(46u, 10u) == 1, "pixel (46, 10), the second instance's tip, pointing up: " << at(46u, 10u));
        CHECK_MESSAGE(at(46u, 34u) == -1, "pixel (46, 34), below the second instance's tail: " << at(46u, 34u));
        CHECK_MESSAGE(at(34u, 44u) == 2, "pixel (34, 44), on the third instance, below the centre: " << at(34u, 44u));
        CHECK_MESSAGE(at(32u, 32u) == -1, "pixel (32, 32), the centre, where no instance is: " << at(32u, 32u));
        for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
