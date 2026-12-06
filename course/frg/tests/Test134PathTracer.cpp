// Lesson 134 · Path tracer scaffolding: a camera, a bounce loop, and an answer known in advance
#include "GpuKit.hpp"
#include "Test134Spirv.hpp"
#include "TestSupport.hpp"
#include <RayTracing/AccelerationInputs.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <PathTracing/PathTracer.hpp>
#include <Pipelines/Pipeline.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::RayTracing;
using namespace FRG::PathTracing;

namespace
{
constexpr float kPi = 3.14159265358979f;
float Dot(Vec3 a, Vec3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
float AngleDegrees(Vec3 a, Vec3 b) { return std::acos(std::fmin(1.0f, Dot(a, b) / std::sqrt(Dot(a, a) * Dot(b, b)))) * 180.0f / kPi; }
bool Near(Vec3 a, Vec3 b, float eps = 1e-5f)
{
    return std::fabs(a[0] - b[0]) <= eps && std::fabs(a[1] - b[1]) <= eps && std::fabs(a[2] - b[2]) <= eps;
}
Bounce Wall(float e, float a) { return {true, {e, e, e}, {a, a, a}}; }
Bounce Miss() { return {false, {}, {}}; }
/// PathRadiance of a path with no steps at all. A loop that does not stop at the end of the steps reads steps[0] of an
/// empty span, through a null pointer: the test framework reports that as this test's crash, and the run ends there.
Vec3 RadianceOfNoSteps(Vec3 sky, uint32_t maxBounces)
{
    return PathRadiance(std::span<const Bounce>{}, sky, maxBounces);
}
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
} // namespace

TEST_SUITE("L134") {

FRG_TEST("The centre of the image looks straight ahead",
         "The middle pixel of an odd-sized image, through its centre, is the camera's forward direction: the "
         "first thing to be right, and the easiest to get subtly wrong with an off-by-half.",
         "u and v are both 0 at x + 0.5 = width / 2: the direction is forward exactly.")
{
    const PathCamera camera{{1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 60.0f};
    const Ray ray = CameraRay(camera, 50u, 30u, {101u, 61u});
    CHECK(Near(ray.origin, {1.0f, 2.0f, 3.0f}));
    CHECK(Near(ray.direction, {0.0f, 0.0f, -1.0f}));
}

FRG_TEST("The top edge is half the field of view above the centre",
         "The vertical field of view is top edge to bottom edge, so the ray through the top edge of the image "
         "makes half that angle with forward.",
         "At the top edge v = 1, scaled by tan(fov / 2): the angle is atan(tan(fov / 2)) = fov / 2.")
{
    const PathCamera camera{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 50.0f};
    const Ray top = CameraRay(camera, 1u, 0u, {2u, 2u}, 0.0f, 0.0f);   // x = 1 with no jitter: the vertical centre line
    CHECK(AngleDegrees(top.direction, camera.forward) == doctest::Approx(25.0f).epsilon(1e-4));
    CHECK(top.direction[1] > 0.0f);
}

FRG_TEST("Row 0 is the top of the image",
         "Images are stored top row first; a camera that puts row 0 at the bottom renders upside down.",
         "v = 1 − 2·(y + jitterY) / height: large at y = 0, negative at the last row.")
{
    const PathCamera camera{};
    CHECK(CameraRay(camera, 5u, 0u, {10u, 10u}).direction[1] > 0.0f);
    CHECK(CameraRay(camera, 5u, 9u, {10u, 10u}).direction[1] < 0.0f);
    CHECK(CameraRay(camera, 0u, 5u, {10u, 10u}).direction[0] < 0.0f);   // column 0: the left
}

FRG_TEST("A wide image looks wider, not squashed",
         "The field of view is vertical; the horizontal one follows from the aspect ratio. A 2:1 image with a "
         "90-degree vertical field sees atan(2) either side of centre, not 45 degrees.",
         "Scale u by tan(fov / 2) times width / height.")
{
    const PathCamera camera{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 90.0f};
    const Ray right = CameraRay(camera, 199u, 50u, {200u, 100u}, 1.0f, 0.0f);   // the right edge, on the centre row
    CHECK(AngleDegrees(right.direction, camera.forward) == doctest::Approx(std::atan(2.0f) * 180.0f / kPi).epsilon(1e-4));
    CHECK(right.direction[0] > 0.0f);
}

FRG_TEST("An up vector that leans still gives a square basis",
         "Callers pass 'up' as the world's up while the camera looks down at the floor, so it is not at right "
         "angles to forward. The image must not shear: the right and true-up axes are rebuilt from it.",
         "right = normalize(cross(forward, up)); trueUp = cross(right, forward), not up itself.")
{
    const float s = std::sqrt(0.5f);
    const PathCamera camera{{0.0f, 0.0f, 0.0f}, {0.0f, -s, -s}, {0.0f, 1.0f, 0.0f}, 60.0f};   // looking 45 degrees down
    CHECK(Near(CameraRay(camera, 50u, 50u, {101u, 101u}).direction, camera.forward));
    const Ray top = CameraRay(camera, 1u, 0u, {2u, 2u}, 0.0f, 0.0f);
    const Ray left = CameraRay(camera, 0u, 1u, {2u, 2u}, 0.0f, 0.0f);
    CHECK(AngleDegrees(top.direction, camera.forward) == doctest::Approx(30.0f).epsilon(1e-4));
    CHECK(left.direction[1] == doctest::Approx(camera.forward[1] / std::sqrt(1.0f + std::pow(std::tan(kPi / 6.0f), 2.0f))).epsilon(1e-4));
}

FRG_TEST("Every direction is unit length",
         "Intersection distances, and every cosine taken later, assume it; an unnormalised ray makes every "
         "distance in the frame wrong by the same unseen factor.",
         "Normalise forward + u·right + v·trueUp.")
{
    const PathCamera camera{{0.0f, 1.0f, 0.0f}, {0.6f, 0.0f, -0.8f}, {0.0f, 1.0f, 0.0f}, 70.0f};
    for (uint32_t y = 0; y < 7u; y += 3u)
        for (uint32_t x = 0; x < 13u; x += 4u) {
            const Vec3 d = CameraRay(camera, x, y, {13u, 7u}, 0.25f, 0.75f).direction;
            CHECK(Dot(d, d) == doctest::Approx(1.0f).epsilon(1e-5));
        }
}

FRG_TEST("A miss brings back the sky, times what survived",
         "The path's throughput is how much of the light at the end still reaches the camera: after a surface "
         "that reflects half, the sky arrives at half strength.",
         "A miss adds throughput × sky and ends the path.")
{
    const std::vector<Bounce> skyOnly{Miss()};
    CHECK(Near(PathRadiance(skyOnly, {0.2f, 0.4f, 0.8f}, 4u), {0.2f, 0.4f, 0.8f}));
    const std::vector<Bounce> oneWall{Wall(1.0f, 0.5f), Miss()};
    CHECK(Near(PathRadiance(oneWall, {0.2f, 0.4f, 0.8f}, 4u), {1.1f, 1.2f, 1.4f}));
    CHECK(Near(RadianceOfNoSteps({1.0f, 1.0f, 1.0f}, 4u), {0.0f, 0.0f, 0.0f}));   // no steps: nothing, not even the sky
}

FRG_TEST("Nothing after a miss counts",
         "A path that escapes is over. Steps recorded after it, by a caller that fills a fixed-size array, "
         "must not add light that never reached the camera.",
         "Break out of the loop at the first miss.")
{
    const std::vector<Bounce> steps{Wall(0.0f, 1.0f), Miss(), Wall(100.0f, 1.0f)};
    CHECK(Near(PathRadiance(steps, {0.5f, 0.5f, 0.5f}, 8u), {0.5f, 0.5f, 0.5f}));
}

FRG_TEST("0 bounces is what the camera sees directly",
         "The bounce count limits reflections, not steps: with 0, a lamp in view is visible and nothing it lights "
         "is. Off by one here, and every image is either too dark or one bounce too bright.",
         "At most maxBounces + 1 steps count.")
{
    const std::vector<Bounce> steps{Wall(1.0f, 0.5f), Wall(1.0f, 0.5f), Wall(1.0f, 0.5f)};
    CHECK(Near(PathRadiance(steps, {9.0f, 9.0f, 9.0f}, 0u), {1.0f, 1.0f, 1.0f}));
    CHECK(Near(PathRadiance(steps, {9.0f, 9.0f, 9.0f}, 1u), {1.5f, 1.5f, 1.5f}));
    CHECK(Near(PathRadiance(steps, {9.0f, 9.0f, 9.0f}, 2u), {1.75f, 1.75f, 1.75f}));
}

FRG_TEST("Each colour channel travels on its own",
         "A red wall reflects red: throughput is a colour, not a number. Folding it to one value is the classic way "
         "to lose colour bleeding before it has been seen.",
         "Multiply throughput by albedo per channel.")
{
    const std::vector<Bounce> steps{{true, {0.0f, 0.0f, 0.0f}, {1.0f, 0.5f, 0.0f}}, Miss()};
    CHECK(Near(PathRadiance(steps, {2.0f, 2.0f, 2.0f}, 3u), {2.0f, 1.0f, 0.0f}));
}

FRG_TEST("The furnace has an exact answer",
         "Every step inside the furnace finds the same wall, so the radiance is E·(1 − a^(n+1)) / (1 − a) whatever "
         "directions were chosen: the one test of a random algorithm that needs no tolerance for noise.",
         "The sum of a geometric series, per channel.")
{
    CHECK(Near(FurnaceRadiance({1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, 5u), {1.0f, 1.0f, 1.0f}));
    CHECK(Near(FurnaceRadiance({1.0f, 1.0f, 1.0f}, {0.5f, 0.5f, 0.5f}, 2u), {1.75f, 1.75f, 1.75f}));
    CHECK(Near(FurnaceRadiance({2.0f, 1.0f, 0.5f}, {0.8f, 0.5f, 0.25f}, 3u),
               {2.0f * 2.952f, 1.0f * 1.875f, 0.5f * 1.328125f}, 1e-4f));
    // The most bounces a uint32_t holds: maxBounces + 1 must not wrap to 0 steps. a^(n + 1) is then 0, and E / (1 - a)
    // is 2 for E 1 and a 0.5.
    CHECK(Near(FurnaceRadiance({1.0f, 1.0f, 1.0f}, {0.5f, 0.5f, 0.5f}, 4294967295u), {2.0f, 2.0f, 2.0f}));
}

FRG_TEST("A furnace that reflects everything still has an answer",
         "With albedo 1 the formula divides zero by zero; the right answer is E × (n + 1): every step returns E, "
         "undimmed. It is the case an energy-conservation test is built on.",
         "Where a channel's albedo is 1, E·(n + 1).")
{
    const Vec3 r = FurnaceRadiance({0.5f, 0.5f, 0.5f}, {1.0f, 1.0f, 0.5f}, 3u);
    CHECK(Near(r, {2.0f, 2.0f, 0.9375f}));
    CHECK(std::isfinite(r[0]));
}

FRG_TEST("The bounce loop agrees with the furnace, for any albedo and depth",
         "PathRadiance on a furnace's path must match the closed form. This is the check the GPU image repeats "
         "for every pixel.",
         "Nothing new to write: if the loop's arithmetic is right, they agree.")
{
    for (float a : {0.0f, 0.3f, 0.5f, 0.9f, 0.99f, 1.0f})
        for (uint32_t n : {0u, 1u, 4u, 16u}) {
            const std::vector<Bounce> steps(n + 1u, Wall(0.7f, a));
            const Vec3 loop = PathRadiance(steps, {0.0f, 0.0f, 0.0f}, n);
            const Vec3 exact = FurnaceRadiance({0.7f, 0.7f, 0.7f}, {a, a, a}, n);
            CHECK(loop[0] == doctest::Approx(exact[0]).epsilon(1e-5));
        }
}

FRG_TEST("A frame's plan: rays, memory and workgroups",
         "Before a buffer is made: how many rays the worst frame traces, how big the accumulation is, and how the "
         "dispatch covers the image.",
         "rays = w·h·spp·(maxBounces + 1); bytes = w·h·16; groups = DispatchFor({w, h, 1}, local).")
{
    const PathTracerPlan plan = PlanPathTracer({1920u, 1080u}, 4u, 3u, {8u, 8u, 1u});
    CHECK(plan.maxRaysPerFrame == 33177600ull);
    CHECK(plan.accumulationBytes == 33177600ull);
    CHECK(plan.groups.x == 240u);
    CHECK(plan.groups.y == 135u);
    CHECK(plan.groups.z == 1u);
    const PathTracerPlan odd = PlanPathTracer({1001u, 7u}, 1u, 0u, {16u, 16u, 1u});
    CHECK(odd.groups.x == 63u);
    CHECK(odd.groups.y == 1u);
}

FRG_TEST("A large frame's ray count needs 64 bits",
         "8K at 64 samples and 8 bounces is about 19 billion rays: more than four times what 32 bits hold. Counted in 32 "
         "bits it wraps silently, and the budget from Lesson 133 believes the frame is cheap.",
         "Widen to uint64_t before the first multiplication, not after the last.")
{
    const PathTracerPlan plan = PlanPathTracer({7680u, 4320u}, 64u, 8u, {8u, 8u, 1u});
    CHECK(plan.maxRaysPerFrame == 19110297600ull);
    CHECK(plan.accumulationBytes == 530841600ull);
}

// ------------------------------------------------------------------ paths traced on the GPU

FRG_TEST("Paths traced on the GPU fold to what the GPU added up, and in the furnace to FurnaceRadiance",
         "128 paths traced by ray queries in a box from -1 to 1, each step's wall written down: 64 in the closed box, "
         "every wall emitting 0.2 and reflecting (0.8, 0.5, 0.2), and 64 in the box open at the front, five walls of "
         "five materials under a sky, where paths escape. PathRadiance of each path's steps, at 0 to 3 bounces, must "
         "equal what the GPU added up as it went, and in the closed box FurnaceRadiance.",
         "Only the furnace's paths wrong: the loop's arithmetic, the order of adding and multiplying. Only the open "
         "box's: what a miss adds, or the steps after it.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(RayQueriesOffered(), "the GPU lacks VK_KHR_acceleration_structure, VK_KHR_ray_query or VK_KHR_deferred_host_operations");
    const FRG::Test::ValidationWatch watch;
    {
        VkPhysicalDeviceAccelerationStructureFeaturesKHR asf{};
        asf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR; asf.accelerationStructure = VK_TRUE;
        VkPhysicalDeviceRayQueryFeaturesKHR rqf{};
        rqf.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR; rqf.rayQuery = VK_TRUE;
        auto kit = FRG::Test::MakeKit([&](DeviceBuilder& b) {
            b.SetComputeRequired(true).SetBufferDeviceAddress(true).AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
             .AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME).AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
             .AddExtensionStruct(&asf).AddExtensionStruct(&rqf);
        }, true);
        const Device& dev = kit->gpu.device;
        const VkDevice d = dev.Handle();
        auto P = [&](const char* n) { return vkGetDeviceProcAddr(d, n); };
        auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(P("vkGetAccelerationStructureBuildSizesKHR"));
        auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(P("vkCreateAccelerationStructureKHR"));
        auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(P("vkDestroyAccelerationStructureKHR"));
        auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(P("vkCmdBuildAccelerationStructuresKHR"));
        auto asAddress = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(P("vkGetAccelerationStructureDeviceAddressKHR"));
        REQUIRE((getSizes && createAs && destroyAs && buildAs && asAddress));
        std::vector<Buffer> keep;
        keep.reserve(16);
        auto hostBuffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> Buffer& {
            keep.push_back(FRG::Test::MakeBuffer(*kit, size, usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, MemoryUsage::HostVisible));
            if (data) std::memcpy(keep.back().MappedData(), data, size_t(size));
            return keep.back();
        };
        std::vector<VkAccelerationStructureKHR> structures;
        struct Made { VkAccelerationStructureKHR as; VkAccelerationStructureBuildGeometryInfoKHR info; };
        auto make = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& g, uint32_t primitives) {
            Made m{};
            m.info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR; m.info.type = type;
            m.info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR; m.info.geometryCount = 1u; m.info.pGeometries = &g;
            VkAccelerationStructureBuildSizesInfoKHR sz{};
            sz.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
            getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &m.info, &primitives, &sz);
            Buffer& storage = hostBuffer(sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
            VkAccelerationStructureCreateInfoKHR ci{};
            ci.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR; ci.buffer = storage.Handle(); ci.size = sz.accelerationStructureSize; ci.type = type;
            REQUIRE(createAs(d, &ci, nullptr, &m.as) == VK_SUCCESS);
            structures.push_back(m.as);
            m.info.dstAccelerationStructure = m.as;
            m.info.scratchData.deviceAddress = AlignUp(*hostBuffer(sz.buildScratchSize + 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr).DeviceAddress(), 256u);
            return m;
        };
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
        // The box's faces in order, floor, ceiling, left, right, back, front, two triangles each: the first five one bottom
        // level, primitive p on face p / 2; the front, the other.
        const float quads[6][4][3] = {{{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}},  {{-1, 1, -1}, {-1, 1, 1}, {1, 1, 1}, {1, 1, -1}},
                                      {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},  {{1, -1, -1}, {1, 1, -1}, {1, 1, 1}, {1, -1, 1}},
                                      {{-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}, {1, -1, -1}},  {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}};
        std::vector<float> vertices[2];
        std::vector<uint32_t> indices[2];
        for (uint32_t f = 0; f < 6u; ++f)
        {
            const int part = f == 5u ? 1 : 0;
            const uint32_t base = uint32_t(vertices[part].size() / 3u);
            for (const auto& c : quads[f]) vertices[part].insert(vertices[part].end(), {c[0], c[1], c[2]});
            for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) indices[part].push_back(base + k);
        }
        Made blas[2];
        VkDeviceAddress blasAddress[2]{};
        std::vector<BlasGeometry> geometries;             // the builds point at these: they must outlive the loop
        geometries.reserve(2);
        for (int part = 0; part < 2; ++part)
        {
            TriangleMeshDesc mesh;
            mesh.vertexAddress = *hostBuffer(vertices[part].size() * 4u, input, vertices[part].data()).DeviceAddress();
            mesh.vertexCount = uint32_t(vertices[part].size() / 3u); mesh.vertexStride = 12u;
            mesh.indexAddress = *hostBuffer(indices[part].size() * 4u, input, indices[part].data()).DeviceAddress();
            mesh.indexCount = uint32_t(indices[part].size());
            geometries.push_back(DescribeTriangles(mesh));
            blas[part] = make(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, geometries.back().geometry, mesh.indexCount / 3u);
            VkAccelerationStructureDeviceAddressInfoKHR ai{};
            ai.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR; ai.accelerationStructure = blas[part].as;
            blasAddress[part] = asAddress(d, &ai);
        }
        // Two instances, the identity: the five faces, custom index 0, mask 0x01; the front, custom index 1, mask 0x02.
        VkAccelerationStructureInstanceKHR records[2]{};
        for (uint32_t k = 0; k < 2u; ++k)
        {
            AsInstanceDesc id;
            id.transform = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
            id.customIndex = k;
            id.mask = k == 0u ? 0x01u : 0x02u;
            id.blas = blasAddress[k];
            const auto record = MakeInstance(id);
            REQUIRE(record);
            records[k] = *record;
        }
        VkAccelerationStructureGeometryKHR tg{};
        tg.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR; tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        tg.geometry.instances.data.deviceAddress = *hostBuffer(sizeof records, input, records).DeviceAddress();
        Made tlas = make(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, 2u);
        // The camera rays, CameraRay's, through an 8 x 8 image: from the centre of the closed box, and from (0, 0, 0.5) in
        // the open one, both looking at the back wall.
        struct GpuRay { float origin[4]; float direction[4]; };
        std::vector<GpuRay> rays;
        const PathCamera inside{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 70.0f};
        const PathCamera nearFront{{0.0f, 0.0f, 0.5f}, {0.0f, 0.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, 70.0f};
        for (int box = 0; box < 2; ++box)
            for (uint32_t i = 0; i < 64u; ++i)
            {
                const Ray r = box == 0 ? CameraRay(inside, i % 8u, i / 8u, {8u, 8u})
                                       : CameraRay(nearFront, i % 8u, i / 8u, {8u, 8u}, 0.25f, 0.75f);
                rays.push_back({{r.origin[0], r.origin[1], r.origin[2], 0.0f}, {r.direction[0], r.direction[1], r.direction[2], 0.0f}});
            }
        struct GpuPath { uint32_t face[4]; float radiance[4][4]; };
        static_assert(sizeof(GpuPath) == 80u);
        Buffer& rayBuffer = hostBuffer(rays.size() * sizeof(GpuRay), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, rays.data());
        Buffer& pathBuffer = hostBuffer(rays.size() * sizeof(GpuPath), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                          .AddBinding(2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test134::k_paths_comp)).AddDescriptorSetLayout(*layout).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteAccelerationStructure(0u, tlas.as)
            .WriteBuffer(1u, rayBuffer.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .WriteBuffer(2u, pathBuffer.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        const VkAccelerationStructureBuildRangeInfoKHR ranges[3] = {{10u, 0u, 0u, 0u}, {2u, 0u, 0u, 0u}, {2u, 0u, 0u, 0u}};
        const VkAccelerationStructureBuildRangeInfoKHR* r0 = &ranges[0];
        const VkAccelerationStructureBuildRangeInfoKHR* r1 = &ranges[1];
        const VkAccelerationStructureBuildRangeInfoKHR* r2 = &ranges[2];
        auto barrier = [](VkCommandBuffer c, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
                          VkAccessFlags2 dstAccess) {
            VkMemoryBarrier2 mb{};
            mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            mb.srcStageMask = srcStage; mb.srcAccessMask = srcAccess; mb.dstStageMask = dstStage; mb.dstAccessMask = dstAccess;
            VkDependencyInfo di{};
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(c, &di);
        };
        const VkPipelineStageFlags2 build = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            buildAs(c, 1u, &blas[0].info, &r0);
            buildAs(c, 1u, &blas[1].info, &r1);
            barrier(c, build, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, build, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
            buildAs(c, 1u, &tlas.info, &r2);
            barrier(c, build, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            vkCmdDispatch(c, 2u, 1u, 1u);
            barrier(c, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT,
                    VK_ACCESS_2_HOST_READ_BIT);
        });
        std::vector<GpuPath> paths(rays.size());
        std::memcpy(paths.data(), pathBuffer.MappedData(), paths.size() * sizeof(GpuPath));
        // The open box's walls, as the shader has them: floor, ceiling, left, right, back; and the sky.
        const Vec3 emission[5] = {{0.0f, 0.0f, 0.0f}, {1.5f, 1.4f, 1.2f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, {0.1f, 0.2f, 0.3f}};
        const Vec3 albedo[5] = {{0.7f, 0.7f, 0.7f}, {0.5f, 0.5f, 0.5f}, {0.75f, 0.15f, 0.12f}, {0.15f, 0.6f, 0.2f}, {0.4f, 0.4f, 0.9f}};
        const Vec3 sky{0.3f, 0.5f, 1.0f};
        int wrong = 0, escaped = 0, openFull = 0, furnaceFull = 0;
        for (size_t k = 0; k < paths.size(); ++k)
        {
            const bool furnace = k < 64u;
            std::vector<Bounce> steps;
            for (uint32_t s = 0; s < 4u; ++s)
            {
                const uint32_t f = paths[k].face[s];
                if (f == 0xFFFFFFFFu) steps.push_back(Miss());
                else if (furnace) steps.push_back({true, {0.2f, 0.2f, 0.2f}, {0.8f, 0.5f, 0.2f}});
                else steps.push_back({true, emission[std::min(f, 4u)], albedo[std::min(f, 4u)]});
            }
            const bool missed = std::any_of(steps.begin(), steps.end(), [](const Bounce& b) { return !b.hit; });
            (furnace ? furnaceFull : openFull) += !missed;
            escaped += !furnace && missed;
            for (uint32_t n = 0; n < 4u; ++n)
            {
                const Vec3 folded = PathRadiance(steps, sky, n);
                const Vec3 gpu{paths[k].radiance[n][0], paths[k].radiance[n][1], paths[k].radiance[n][2]};
                // A path that slipped out of the closed box at an edge is held to what the GPU added up only: Lesson 134
                // measured one of 33.6 million at 1,024 samples a pixel (in the lit half) and one of 2.1 million in each
                // of two changed shaders (one of them in the furnace).
                const Vec3 exact = furnace && !missed ? FurnaceRadiance({0.2f, 0.2f, 0.2f}, {0.8f, 0.5f, 0.2f}, n) : gpu;
                if (!Near(folded, gpu, 1e-4f) || !Near(folded, exact, 1e-4f))
                {
                    ++wrong;
                    MESSAGE("path " << k << (furnace ? " in the furnace" : " in the open box") << ", " << n << " bounces: PathRadiance ("
                            << folded[0] << ", " << folded[1] << ", " << folded[2] << "), the GPU added up (" << gpu[0] << ", " << gpu[1]
                            << ", " << gpu[2] << ")" << (furnace ? ", FurnaceRadiance (" + std::to_string(exact[0]) + ", " +
                                                                     std::to_string(exact[1]) + ", " + std::to_string(exact[2]) + ")" : std::string()));
                }
            }
        }
        CHECK_MESSAGE(wrong == 0, wrong << " of 512 path and bounce count pairs disagree");
        CHECK_MESSAGE(furnaceFull >= 60, "only " << furnaceFull << " of the furnace's 64 paths found a wall at every step");
        CHECK_MESSAGE(escaped >= 8, "only " << escaped << " paths escaped to the sky: the open box does not test a miss");
        CHECK_MESSAGE(openFull >= 8, "only " << openFull << " open-box paths found a wall at every step");
        for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
