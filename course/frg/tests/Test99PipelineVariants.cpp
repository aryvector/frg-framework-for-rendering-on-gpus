/**
 * @file    Test99PipelineVariants.cpp
 * @brief   Lesson 99. Pipeline variants: which keys are valid and why not, which are the same pipeline, and the
 *          specialization data that tells one compiled shader its variant, judged on the GPU by what the shader saw.
 */
#include "GpuKit.hpp"
#include "Test99Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <Shaders/PipelineVariants.hpp>

#include <cstring>
#include <string>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;

namespace
{
enum : uint32_t { kNormalMap, kTangents, kAlphaTest, kAlphaBlend, kShadows, kSoftShadows, kFog, kHeightFog };
constexpr uint32_t Bit(uint32_t f) { return 1u << f; }

// The lesson's eight features.
std::vector<Feature> LessonFeatures()
{
    std::vector<Feature> f(8);
    f[kNormalMap]   = {"normal map",   Bit(kTangents), 0u, 0u};
    f[kTangents]    = {"tangents",     0u, 0u, 0u};
    f[kAlphaTest]   = {"alpha test",   0u, Bit(kAlphaBlend), 0u};
    f[kAlphaBlend]  = {"alpha blend",  0u, Bit(kAlphaTest), 0u};
    f[kShadows]     = {"shadows",      0u, 0u, 0u};
    f[kSoftShadows] = {"soft shadows", 0u, 0u, Bit(kShadows)};
    f[kFog]         = {"fog",          0u, 0u, 0u};
    f[kHeightFog]   = {"height fog",   0u, 0u, Bit(kFog)};
    return f;
}
} // namespace

TEST_SUITE("L99") {

FRG_TEST("A feature without what it needs is not a valid key",
         "Normal mapping reads tangents. A pipeline with one and not the other "
         "compiles a shader that reads an input nothing provides.",
         "needs: every bit it names must be on whenever this feature is, all of them, not any one.")
{
    const auto f = LessonFeatures();
    CHECK_FALSE(IsValidKey(f, Bit(kNormalMap)));
    CHECK(IsValidKey(f, Bit(kNormalMap) | Bit(kTangents)));
    CHECK(IsValidKey(f, Bit(kTangents)));
    const std::vector<Feature> two{{"a", 0u, 0u, 0u}, {"b", 0u, 0u, 0u}, {"c", Bit(0) | Bit(1), 0u, 0u}};
    CHECK_FALSE(IsValidKey(two, Bit(2) | Bit(0)));
    CHECK(IsValidKey(two, Bit(2) | Bit(1) | Bit(0)));
}

FRG_TEST("Exclusive features cannot both be on",
         "Alpha testing discards a fragment; alpha blending mixes it. A material "
         "is one or the other, and a key with both describes nothing.",
         "excludes: every bit it names must be off whenever this feature is on.")
{
    const auto f = LessonFeatures();
    CHECK_FALSE(IsValidKey(f, Bit(kAlphaTest) | Bit(kAlphaBlend)));
    CHECK(IsValidKey(f, Bit(kAlphaTest)));
}

FRG_TEST("A bit past the features is not a valid key",
         "Eight features use bits 0 to 7. A key with bit 8 set, a material saved when there were nine, names a feature "
         "that is not there; built, it would be some other pipeline under a key nobody can read.",
         "Any bit at or past the number of features makes the key invalid. With 32 features every bit is one's: shift "
         "by 32 is undefined in C++, so do not build the mask that way.")
{
    const auto f = LessonFeatures();
    CHECK_FALSE(IsValidKey(f, Bit(8)));
    CHECK_FALSE(IsValidKey(f, Bit(kTangents) | Bit(31)));
    const std::vector<Feature> wide(32u, Feature{"x", 0u, 0u, 0u});
    CHECK(IsValidKey(wide, Bit(31) | Bit(0)));
}

FRG_TEST("An invalid key says which rule it breaks",
         "A content pipeline rejecting a material with 'invalid key 0x1' costs "
         "someone an afternoon. Naming the features costs nothing.",
         "One sentence per broken rule, in the features' order: \"normal map needs tangents, which is off\", \"alpha test "
         "and alpha blend cannot both be on\". Alpha test and alpha blend exclude each other: one sentence, not two.")
{
    const auto f = LessonFeatures();
    CHECK(ExplainInvalid(f, Bit(kNormalMap) | Bit(kAlphaTest) | Bit(kAlphaBlend)) ==
          std::vector<std::string>{"normal map needs tangents, which is off", "alpha test and alpha blend cannot both be on"});
    CHECK(ExplainInvalid(f, Bit(kTangents)).empty());
}

FRG_TEST("A one-way exclusion and stray bits are explained too",
         "A rule one feature makes about another, not returned, is still broken when both are on; and a stray bit is a "
         "broken key, which ExplainInvalid must not call valid with an empty list.",
         "The exclusion said once, the feature whose rule it is first; then each bit past the features, lowest first.")
{
    const std::vector<Feature> f{{"a", 0u, 0u, 0u}, {"b", 0u, Bit(0), 0u}};
    CHECK(ExplainInvalid(f, Bit(0) | Bit(1)) == std::vector<std::string>{"b and a cannot both be on"});
    CHECK(ExplainInvalid(f, Bit(1) | Bit(3) | Bit(2)) ==
          std::vector<std::string>{"bit 2 names no feature; there are 2", "bit 3 names no feature; there are 2"});
}

FRG_TEST("The rules cut 256 keys to 144",
         "Eight on/off features are 2^8 = 256 keys. A quarter have a normal map "
         "without tangents; a quarter of the rest have both alpha modes. "
         "256 x 3/4 x 3/4 = 144.",
         "Try every key from 0 to 2^N - 1 and count the valid ones.")
{
    CHECK(CountValid(LessonFeatures()) == 144u);
}

FRG_TEST("A bit that changes nothing is cleared",
         "Soft shadows without shadows is the same pipeline as no shadows. Two "
         "keys, one pipeline: build both and you compile and cache it twice.",
         "Clear every bit whose onlyWith bits are not all on: all of them, not any one.")
{
    const auto f = LessonFeatures();
    CHECK(Canonical(f, Bit(kSoftShadows)) == 0u);
    CHECK(Canonical(f, Bit(kSoftShadows) | Bit(kShadows)) == (Bit(kSoftShadows) | Bit(kShadows)));
    CHECK(Canonical(f, Bit(kHeightFog) | Bit(kTangents)) == Bit(kTangents));
    const std::vector<Feature> two{{"a", 0u, 0u, 0u}, {"b", 0u, 0u, 0u}, {"c", 0u, 0u, Bit(0) | Bit(1)}};
    CHECK(Canonical(two, Bit(2) | Bit(0)) == Bit(0));
    CHECK(Canonical(two, Bit(2) | Bit(1) | Bit(0)) == (Bit(2) | Bit(1) | Bit(0)));
}

FRG_TEST("Clearing continues until nothing changes",
         "C only matters with B, and B only matters with A. With A off, B is "
         "cleared, and then C must be too. One pass over the bits in the wrong "
         "order leaves C behind.",
         "Repeat the clearing pass until the key stops changing.")
{
    const std::vector<Feature> f{{"c", 0u, 0u, Bit(1)}, {"b", 0u, 0u, Bit(2)}, {"a", 0u, 0u, 0u}};
    CHECK(Canonical(f, Bit(0) | Bit(1)) == 0u);
    // the same chain the other way round: one pass from the last feature back leaves C behind here
    const std::vector<Feature> g{{"a", 0u, 0u, 0u}, {"b", 0u, 0u, Bit(0)}, {"c", 0u, 0u, Bit(1)}};
    CHECK(Canonical(g, Bit(1) | Bit(2)) == 0u);
}

FRG_TEST("The 144 valid keys are 81 pipelines",
         "The four combinations of shadows and soft shadows are three pipelines: soft "
         "shadows without shadows is no shadows. The same for fog and height fog: "
         "144 x 3/4 x 3/4 = 81.",
         "Count the distinct canonical forms of the valid keys.")
{
    CHECK(CountDistinct(LessonFeatures()) == 81u);
}

FRG_TEST("Materials that differ only in a bit that changes nothing share a pipeline",
         "Two materials, one with soft shadows ticked but shadows off. Same "
         "pipeline; building two is waste.",
         "Canonicalise every used key, then sort and remove duplicates: each pipeline once, ascending.")
{
    const auto f = LessonFeatures();
    const auto v = VariantsToBuild(f, {Bit(kFog), Bit(kFog) | Bit(kSoftShadows), Bit(kFog)});
    CHECK(v == std::vector<uint32_t>{Bit(kFog)});
    const auto w = VariantsToBuild(f, {Bit(kShadows) | Bit(kSoftShadows), Bit(kTangents), Bit(kFog) | Bit(kHeightFog), Bit(kTangents)});
    CHECK(w == (std::vector<uint32_t>{Bit(kTangents), Bit(kShadows) | Bit(kSoftShadows), Bit(kFog) | Bit(kHeightFog)}));
}

FRG_TEST("Invalid keys are not built",
         "A material asking for a contradiction gets no pipeline, and should be "
         "reported, which ExplainInvalid is for, not silently built as something.",
         "Skip any used key that is not valid.")
{
    const auto f = LessonFeatures();
    const auto v = VariantsToBuild(f, {Bit(kNormalMap), Bit(kTangents), Bit(kTangents) | Bit(kNormalMap)});
    CHECK(v == (std::vector<uint32_t>{Bit(kTangents), Bit(kTangents) | Bit(kNormalMap)}));
    // checked as asked, not as made canonical: wet only matters with rain, so wet and dry made canonical is dry alone,
    // which breaks no rule; the material asked for wet and dry, which do
    const std::vector<Feature> weather{{"rain", 0u, 0u, 0u}, {"wet", 0u, 0u, Bit(0)}, {"dry", 0u, Bit(1), 0u}};
    CHECK(VariantsToBuild(weather, {Bit(1) | Bit(2)}).empty());
}

FRG_TEST("One specialization constant per feature, numbered as the feature",
         "The shader declares constant_id = i for feature i. The map entry must "
         "carry the same number, or the data lands on the wrong constant.",
         "entries[i].constantID = i.")
{
    const auto s = SpecializationFor(LessonFeatures(), 0u);
    REQUIRE(s.entries.size() == 8u);
    for (uint32_t i = 0; i < 8u; ++i) CHECK(s.entries[i].constantID == i);
}

FRG_TEST("Each constant is a four-byte VkBool32",
         "A GLSL bool specialization constant is a SPIR-V boolean, and Vulkan "
         "reads its value as a VkBool32. Packed as C++ bools, one byte each, the "
         "offsets are 0, 1, 2 ... and each entry reads its own byte and the next "
         "three, the last three entries past the data. Measured with a messenger "
         "that lets the call through: validation flagged only those three, and the "
         "shader saw five features on that the key had off; with the tests' "
         "messenger the layer stops the call and no pipeline is made.",
         "size = sizeof(VkBool32), offset = i * sizeof(VkBool32).")
{
    const auto s = SpecializationFor(LessonFeatures(), 0u);
    REQUIRE(s.entries.size() == 8u);   // before indexing: the tests share one process
    for (uint32_t i = 0; i < 8u; ++i) {
        CHECK(s.entries[i].size == sizeof(VkBool32));
        CHECK(s.entries[i].offset == i * sizeof(VkBool32));
    }
}

FRG_TEST("The data holds each feature's bit, as 0 or 1",
         "VK_TRUE is 1. Vulkan says an application must pass nothing but VK_TRUE "
         "or VK_FALSE where a VkBool32 is expected; 2 and 64, tangents' and fog's "
         "bits left in place, are neither.",
         "data[i] = (key >> i) & 1.")
{
    const auto s = SpecializationFor(LessonFeatures(), Bit(kTangents) | Bit(kFog));
    REQUIRE(s.data.size() == 8u);
    for (uint32_t i = 0; i < 8u; ++i)
        CHECK(s.data[i] == ((i == kTangents || i == kFog) ? VK_TRUE : VK_FALSE));
}

FRG_TEST("The specialization info points at the data",
         "VkSpecializationInfo is four fields, and a wrong dataSize makes the "
         "driver read too little or too much.",
         "dataSize is the data's size in bytes; the pointers are the vectors' data().")
{
    const auto s = SpecializationFor(LessonFeatures(), Bit(kShadows));
    const VkSpecializationInfo info = s.Info();
    CHECK(info.mapEntryCount == 8u);
    CHECK(info.pMapEntries == s.entries.data());
    CHECK(info.dataSize == 8u * sizeof(VkBool32));
    CHECK(info.pData == static_cast<const void*>(s.data.data()));
}

FRG_TEST("On the GPU: the shader sees the features the key has on, and only those",
         "Eight bool specialization constants, each written out by the shader as it sees it, for two keys. Step 3 "
         "measured what wrong data does: ids from 1 moved the features along, and C++ bools switched five more on, "
         "with a messenger that lets the call through; under this test's messenger the layer stops that call and no "
         "pipeline is made.",
         "Build a compute pipeline with ComputePipelineBuilder's SetSpecialization(SpecializationFor(features, key)); "
         "the Specialization must live until Build returns. The shader writes 1 for a constant it sees on.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Device& device = kit->gpu.device;
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device);
        auto sets = DescriptorAllocator::Create(device);
        REQUIRE((layout && sets));
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        Buffer seen = FRG::Test::MakeBuffer(*kit, 8u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        DescriptorWriter().WriteBuffer(0u, seen.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(device, *set);
        const auto f = LessonFeatures();
        for (const uint32_t key : {Bit(kTangents) | Bit(kFog), Bit(kNormalMap) | Bit(kTangents) | Bit(kAlphaBlend) | Bit(kShadows) | Bit(kHeightFog)})
        {
            std::memset(seen.MappedData(), 0xFF, 8u * 4u);
            const Specialization spec = SpecializationFor(f, key);
            auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test99::k_seen_comp)).SetSpecialization(spec)
                                .AddDescriptorSetLayout(*layout).Build(device);
            REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                pipeline->Bind(cb);
                vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
                vkCmdDispatch(cb, 1u, 1u, 1u);
                VkMemoryBarrier toHost{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
                vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &toHost, 0u, nullptr, 0u,
                                     nullptr);
            });
            const auto words = FRG::Test::Words(seen, 8u);
            for (uint32_t i = 0; i < 8u; ++i)
                CHECK_MESSAGE(words[i] == ((key >> i) & 1u), "key " << key << ": the shader saw " << f[i].name << " as " << words[i]);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
