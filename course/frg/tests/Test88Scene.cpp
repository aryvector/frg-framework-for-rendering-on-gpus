/**
 * @file    Test88Scene.cpp
 * @brief   Lesson 88. Where a shader puts each member of a struct in a buffer, std430 and std140; how many records a
 *          buffer holds; every way a C++ struct disagrees; and the engine's ObjectRecord, written by C++ and read by a
 *          shader.
 */
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test88Spirv.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <GpuDriven/GpuScene.hpp>

#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::GpuDriven;
using T = GlslType;

TEST_SUITE("L88")
{

namespace
{
std::vector<uint32_t> Offsets(const StructLayout& l)
{
    std::vector<uint32_t> out;
    for (const StructMember& m : l.members) out.push_back(m.offset);
    return out;
}

bool Has(const std::vector<std::string>& problems, const std::string& text)
{
    for (const std::string& p : problems)
        if (p.find(text) != std::string::npos) return true;
    return false;
}

// The scene record without its padding: what a C++ struct with the same members is.
struct Unpadded
{
    float transform[16];
    float boundsCentre[3];
    float boundsRadius;
    uint32_t firstVertex, vertexCount, material;
};
static_assert(sizeof(Unpadded) == 92u, "the scene record's members alone are 92 bytes");

// Four records, object i translated to (x, y) of a 2 x 2 grid, radius 0.2, material i; as Record lays them out.
template <typename Record>
std::vector<Record> FourRecords()
{
    std::vector<Record> out(4u);
    const float x[4] = {-0.5f, 0.5f, -0.5f, 0.5f}, y[4] = {-0.5f, -0.5f, 0.5f, 0.5f};
    for (uint32_t i = 0; i < 4u; ++i)
    {
        Record r{};
        for (int c = 0; c < 4; ++c) r.transform[c * 4 + c] = 1.0f;   // identity, column-major
        r.transform[12] = x[i];
        r.transform[13] = y[i];
        r.boundsRadius = 0.2f;
        r.material = i;
        out[i] = r;
    }
    return out;
}

// records.comp over bytes: word 0 its length(), then four words a record it read.
std::vector<uint32_t> ReadOnGpu(const void* bytes, uint32_t size)
{
    std::vector<uint32_t> words;
    auto kit = FRG::Test::MakeKit();
    Device& device = kit->gpu.device;
    Buffer scene = FRG::Test::MakeBuffer(*kit, size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
    Buffer out = FRG::Test::MakeBuffer(*kit, 17u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
    std::memcpy(scene.MappedData(), bytes, size);
    std::memset(out.MappedData(), 0xFF, 17u * 4u);
    auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                      .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
    REQUIRE(layout);
    auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u).Build(device);
    REQUIRE(sets);
    auto set = sets->Allocate(*layout);
    REQUIRE(set);
    DescriptorWriter()
        .WriteBuffer(0u, scene.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1u, out.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(device, *set);
    {
        const FRG::Test::RawCompute records(device.Handle(), test88::k_records_comp, layout->Handle());
        records.Dispatch(*kit, *set, 1u);
    }
    words = FRG::Test::Words(out, 17u);
    return words;
}

float AsFloat(uint32_t bits)
{
    float f = 0.0f;
    std::memcpy(&f, &bits, 4u);
    return f;
}
} // namespace

FRG_TEST("Scalars pack tightly, 4 bytes each",
         "Lesson 88 measured a float, a uint and an int at 0, 4 and 8, and element 1 at 12. Nothing surprising, which is "
         "why the surprises below have tests of their own.",
         "Size 4 and alignment 4 for each; the struct's alignment their largest, 4.")
{
    const StructLayout l = LayoutStruct({T::Float, T::Uint, T::Int});
    REQUIRE(l.members.size() == 3u);
    CHECK(Offsets(l) == std::vector<uint32_t>{0u, 4u, 8u});
    CHECK(l.size == 12u);
    CHECK(l.alignment == 4u);
}

FRG_TEST("A vec3 is 12 bytes aligned to 16: after a float it starts at 16",
         "Lesson 88 measured a float then a vec3 at 0 and 16, element 1 at 32. C++ puts a float[3] at 4, and every "
         "member after it is then off.",
         "vec3: size 12, alignment 16.")
{
    const StructLayout l = LayoutStruct({T::Float, T::Vec3});
    REQUIRE(l.members.size() == 2u);
    CHECK(l.members[1].offset == 16u);
    CHECK(l.members[1].size == 12u);
    CHECK(l.members[1].alignment == 16u);
    CHECK(l.size == 32u);
}

FRG_TEST("A scalar after a vec3 fills its fourth slot",
         "Lesson 88 measured a vec3 then a float at 0 and 12, element 1 at 16: the pairing the scene record uses for its "
         "bounds, a centre and a radius in 16 bytes.",
         "The float's alignment is 4, so it sits at 12.")
{
    const StructLayout l = LayoutStruct({T::Vec3, T::Float});
    CHECK(Offsets(l) == std::vector<uint32_t>{0u, 12u});
    CHECK(l.size == 16u);
}

FRG_TEST("A vec3 after a vec3 starts at 16",
         "Lesson 88 measured two vec3s at 0 and 16, element 1 at 32. Two float[3] in C++ sit at 0 and 12: the second "
         "reads one component shifted, which looks like a wrong value rather than a layout.",
         "Each vec3 aligned to 16 on its own.")
{
    const StructLayout l = LayoutStruct({T::Vec3, T::Vec3});
    CHECK(Offsets(l) == std::vector<uint32_t>{0u, 16u});
    CHECK(l.size == 32u);
}

FRG_TEST("A mat4 is 64 bytes aligned to 16",
         "Lesson 88 measured a float then a mat4 at 0 and 16, element 1 at 80: four vec4 columns.",
         "Size 64, alignment 16.")
{
    const StructLayout l = LayoutStruct({T::Float, T::Mat4});
    REQUIRE(l.members.size() == 2u);
    CHECK(Offsets(l) == std::vector<uint32_t>{0u, 16u});
    CHECK(l.members[1].size == 64u);
    CHECK(l.size == 80u);
}

FRG_TEST("A vec2 is aligned to 8 and a vec4 to 16: after a float, at 8 and at 16",
         "Lesson 88 measured a float then a vec2 at 0 and 8, element 1 at 16, and a float then a vec4 at 0 and 16, "
         "element 1 at 32, under std430 and std140 alike. C++ puts a float[2] or a float[4] at 4.",
         "vec2: size 8, alignment 8. vec4: size 16, alignment 16.")
{
    const StructLayout a = LayoutStruct({T::Float, T::Vec2});
    REQUIRE(a.members.size() == 2u);
    CHECK(a.members[1].offset == 8u);
    CHECK(a.members[1].size == 8u);
    CHECK(a.members[1].alignment == 8u);
    CHECK(a.size == 16u);
    const StructLayout b = LayoutStruct({T::Float, T::Vec4});
    REQUIRE(b.members.size() == 2u);
    CHECK(b.members[1].offset == 16u);
    CHECK(b.members[1].size == 16u);
    CHECK(b.members[1].alignment == 16u);
    CHECK(b.size == 32u);
    CHECK(LayoutStruct({T::Float, T::Vec2}, BlockRules::Std140).size == 16u);
    CHECK(LayoutStruct({T::Float, T::Vec4}, BlockRules::Std140).size == 32u);
}

FRG_TEST("A struct rounds up to its largest alignment: the scene record is 96",
         "Lesson 88 measured the scene record's members at 0, 64, 76, 80, 84 and 88, and element 1 at 96. Its members "
         "end at 92; the array steps by 96.",
         "The end of the last member rounded up to the struct's alignment, 16.")
{
    const StructLayout l = LayoutStruct({T::Mat4, T::Vec3, T::Float, T::Uint, T::Uint, T::Uint});
    CHECK(Offsets(l) == std::vector<uint32_t>{0u, 64u, 76u, 80u, 84u, 88u});
    CHECK(l.alignment == 16u);
    CHECK(l.size == 96u);
    CHECK(ArrayStride(l) == 96u);
}

FRG_TEST("Under std430 three scalars are 12 bytes; under std140, 16",
         "Lesson 88 measured two structs of three scalars under both: the members at 0, 4 and 8 in each, element 1 at "
         "12 under std430 and at 16 under std140. Every struct it measured with a vec2, vec3, vec4 or mat4 in it was the "
         "same under both.",
         "std140 rounds a struct's alignment up to 16; its members are placed as std430 places them.")
{
    const StructLayout a = LayoutStruct({T::Uint, T::Uint, T::Uint}, BlockRules::Std430);
    const StructLayout b = LayoutStruct({T::Uint, T::Uint, T::Uint}, BlockRules::Std140);
    CHECK(Offsets(a) == std::vector<uint32_t>{0u, 4u, 8u});
    CHECK(Offsets(b) == std::vector<uint32_t>{0u, 4u, 8u});
    CHECK(a.size == 12u);
    CHECK(b.size == 16u);
    CHECK(b.alignment == 16u);
    const StructLayout c = LayoutStruct({T::Mat4, T::Vec3, T::Float, T::Uint, T::Uint, T::Uint}, BlockRules::Std140);
    CHECK(c.size == 96u);
    CHECK(Offsets(c) == std::vector<uint32_t>{0u, 64u, 76u, 80u, 84u, 88u});
}

FRG_TEST("Records in a buffer are its bytes over the stride, whole records only",
         "Lesson 88 measured length() of the scene's array: 4 for 384 bytes at 96, and 3 for 368 bytes, four 92-byte "
         "C++ records: the shader's fourth element was never read.",
         "bufferBytes / ArrayStride(layout), in whole numbers.")
{
    const StructLayout l = LayoutStruct({T::Mat4, T::Vec3, T::Float, T::Uint, T::Uint, T::Uint});
    CHECK(RecordsInBuffer(384u, l) == 4u);
    CHECK(RecordsInBuffer(368u, l) == 3u);
    CHECK(RecordsInBuffer(95u, l) == 0u);
}

FRG_TEST("A size mismatch says which elements it shifts, and by how much",
         "92 against 96: Lesson 88 measured object 0 read right and object 1 from 4 bytes off, its material the bits of "
         "1.0. The report says that, not just two numbers.",
         "\"C++ steps by 92 bytes, the shader by 96: element 0 is read right, element 1 from 4 bytes off, and each later "
         "one 4 bytes further\".")
{
    const StructLayout l = LayoutStruct({T::Mat4, T::Vec3, T::Float, T::Uint, T::Uint, T::Uint});
    const std::vector<std::string> p = CompareLayout(l, {0u, 64u, 76u, 80u, 84u, 88u}, 92u);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "C++ steps by 92 bytes, the shader by 96: element 0 is read right, element 1 from 4 bytes off, and each "
                  "later one 4 bytes further");
    const std::vector<std::string> q = CompareLayout(LayoutStruct({T::Uint, T::Uint, T::Uint}), {0u, 4u, 8u}, 16u);
    REQUIRE(q.size() == 1u);
    CHECK(Has(q, "C++ steps by 16 bytes, the shader by 12"));
    CHECK(Has(q, "element 1 from 4 bytes off"));
}

FRG_TEST("An offset mismatch names the member and both offsets",
         "Two float[3] in C++ against two vec3s: the second at 12 on one side and 16 on the other, and the sizes 24 and "
         "32 follow from it.",
         "\"member 1: C++ puts it at 12, the shader at 16\"; then the size.")
{
    const StructLayout l = LayoutStruct({T::Vec3, T::Vec3});
    const std::vector<std::string> p = CompareLayout(l, {0u, 12u}, 24u);
    REQUIRE(p.size() == 2u);
    CHECK(p[0] == "member 1: C++ puts it at 12, the shader at 16");
    CHECK(p[1] == "C++ steps by 24 bytes, the shader by 32: element 1 from 8 bytes off, and each later one 8 bytes further");
    CHECK_MESSAGE(!Has(p, "element 0 is read right"), "member 1 of element 0 is read from the wrong place, so element 0 "
                                                      "is not read right");
}

FRG_TEST("A member count mismatch is reported, and the members both have are compared",
         "A C++ struct that left a member out: the count says so, and the members before it still agree.",
         "\"C++ has 2 members, the shader 3\"; compare as many as both have.")
{
    const StructLayout l = LayoutStruct({T::Uint, T::Uint, T::Uint});
    const std::vector<std::string> p = CompareLayout(l, {0u, 4u}, 12u);
    REQUIRE(p.size() == 1u);
    CHECK(p[0] == "C++ has 2 members, the shader 3");
    CHECK(CompareLayout(l, {0u, 4u, 8u}, 12u).empty());
}

FRG_TEST("The engine's ObjectRecord matches its GLSL declaration",
         "The struct in GpuScene.hpp is what a scene uploads. Checked with your calculator, the engine's record is right "
         "by construction, and your calculator is checked against a struct you did not write.",
         "offsetof for each member, sizeof for the whole.")
{
    const StructLayout l = LayoutStruct({T::Mat4, T::Vec3, T::Float, T::Uint, T::Uint, T::Uint});
    const std::vector<uint32_t> offsets = {
        uint32_t(offsetof(ObjectRecord, transform)),   uint32_t(offsetof(ObjectRecord, boundsCentre)),
        uint32_t(offsetof(ObjectRecord, boundsRadius)), uint32_t(offsetof(ObjectRecord, firstVertex)),
        uint32_t(offsetof(ObjectRecord, vertexCount)),  uint32_t(offsetof(ObjectRecord, material)),
    };
    CHECK(CompareLayout(l, offsets, uint32_t(sizeof(ObjectRecord))).empty());
}

FRG_TEST("On the GPU: each member is where the layout says, std430 and std140",
         "The shader is the judge: it writes a marker into each member of element 1, and the test finds each one. A "
         "struct of every type the engine knows but vec4, and one of three scalars, each in a std430 block and a std140 "
         "block.",
         "Each marker's byte, less element 1's, is the member's offset; element 1's is the stride.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Device& device = kit->gpu.device;
        std::vector<Buffer> buffers;
        for (int k = 0; k < 4; ++k)
        {
            buffers.push_back(FRG::Test::MakeBuffer(*kit, 1024u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached));
            std::memset(buffers.back().MappedData(), 0, 1024u);
        }
        DescriptorSetLayoutBuilder lb;
        for (uint32_t k = 0; k < 4u; ++k) lb.AddBinding(k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
        auto layout = lb.Build(device);
        REQUIRE(layout);
        auto sets = DescriptorAllocatorBuilder().SetSetsPerPool(1u).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4u).Build(device);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter writer;
        for (uint32_t k = 0; k < 4u; ++k) writer.WriteBuffer(k, buffers[k].Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        writer.Update(device, *set);
        {
            const FRG::Test::RawCompute probe(device.Handle(), test88::k_probe_comp, layout->Handle());
            probe.Dispatch(*kit, *set, 1u);
        }
        const std::vector<T> big = {T::Float, T::Vec3, T::Float, T::Vec3, T::Mat4, T::Uint, T::Vec2, T::Int};
        const std::vector<T> small = {T::Float, T::Uint, T::Int};
        const struct { const std::vector<T>* members; BlockRules rules; const char* name; } blocks[4] = {
            {&big, BlockRules::Std430, "the big struct, std430"}, {&big, BlockRules::Std140, "the big struct, std140"},
            {&small, BlockRules::Std430, "three scalars, std430"}, {&small, BlockRules::Std140, "three scalars, std140"}};
        for (int k = 0; k < 4; ++k)
        {
            const std::vector<uint32_t> w = FRG::Test::Words(buffers[k], 256u);
            const std::vector<T>& types = *blocks[k].members;
            std::vector<int> at(types.size(), -1);
            for (uint32_t i = 0; i < 256u; ++i)
                for (size_t m = 0; m < types.size(); ++m)
                {
                    const bool integer = types[m] == T::Uint || types[m] == T::Int;
                    const bool found = integer ? w[i] == uint32_t(1000u + m) : AsFloat(w[i]) == float(1000u + m);
                    if (at[m] < 0 && found) at[m] = int(i) * 4;
                }
            const StructLayout l = LayoutStruct(types, blocks[k].rules);
            REQUIRE(l.members.size() == types.size());
            CHECK_MESSAGE(at[0] == int(ArrayStride(l)), blocks[k].name << ": element 1 at " << at[0] << ", the layout's stride "
                                                                      << ArrayStride(l));
            for (size_t m = 0; m < types.size(); ++m)
                CHECK_MESSAGE(at[m] - at[0] == int(l.members[m].offset), blocks[k].name << ", member " << m << ": at "
                                                                                       << at[m] - at[0] << " on the GPU, "
                                                                                       << l.members[m].offset << " in the layout");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("On the GPU: ObjectRecords are read right, and unpadded ones from 4 bytes further each",
         "Four records written by C++, read by a shader. With the engine's 96-byte ObjectRecord, every field and length() "
         "are right. Without the padding, 92 bytes: object 0 right, object 1 from 4 bytes off (Lesson 88 measured its "
         "material as the bits of 1.0), and length() what RecordsInBuffer says.",
         "LayoutStruct of the scene record; RecordsInBuffer of the bytes uploaded; element 1 read 4 bytes on, so its "
         "material is the word C++ wrote 4 bytes further, the first of record 2's transform, 1.0.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        const StructLayout l = LayoutStruct({T::Mat4, T::Vec3, T::Float, T::Uint, T::Uint, T::Uint});
        const std::vector<ObjectRecord> padded = FourRecords<ObjectRecord>();
        const std::vector<uint32_t> a = ReadOnGpu(padded.data(), uint32_t(sizeof(ObjectRecord) * 4u));
        CHECK(a[0] == RecordsInBuffer(sizeof(ObjectRecord) * 4u, l));
        CHECK(a[0] == 4u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            CHECK(AsFloat(a[1u + 4u * i]) == padded[i].transform[12]);
            CHECK(AsFloat(a[2u + 4u * i]) == padded[i].transform[13]);
            CHECK(AsFloat(a[3u + 4u * i]) == 0.2f);
            CHECK(a[4u + 4u * i] == i);
        }
        const std::vector<Unpadded> unpadded = FourRecords<Unpadded>();
        const std::vector<uint32_t> b = ReadOnGpu(unpadded.data(), uint32_t(sizeof(Unpadded) * 4u));
        CHECK(b[0] == RecordsInBuffer(sizeof(Unpadded) * 4u, l));
        CHECK(b[0] == 3u);
        CHECK(AsFloat(b[1]) == -0.5f);
        CHECK(b[4] == 0u);
        CHECK_MESSAGE(b[8] == 0x3F800000u, "object 1's material read as " << b[8] << ", not the bits of 1.0");
        CHECK(b[13] == 0xFFFFFFFFu);   // object 3: not read
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An empty struct is 0 bytes, aligned to 4 or 16, and a buffer holds none of it",
         "GpuScene.hpp promises an empty struct size 0 and alignment 4 (std430) or 16 (std140). RecordsInBuffer divides "
         "by the size: for a size of 0 it must say none, not divide by 0, which TestEngine reports as a crash, CRASHED "
         "'Divide by zero error'.",
         "The struct's alignment starts at 4 or 16 before any member raises it; RecordsInBuffer returns 0 for a size of "
         "0 before it divides.")
{
    const StructLayout a = LayoutStruct({});
    const StructLayout b = LayoutStruct({}, BlockRules::Std140);
    CHECK(a.members.empty());
    CHECK(a.size == 0u);
    CHECK(a.alignment == 4u);
    CHECK(b.size == 0u);
    CHECK(b.alignment == 16u);
    CHECK(RecordsInBuffer(1000u, a) == 0u);
    CHECK(RecordsInBuffer(1000u, StructLayout{}) == 0u);
}

} // TEST_SUITE
