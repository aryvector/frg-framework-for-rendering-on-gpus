// fixit 81a - "The dispatch did no work." Run it, read what it reports, and fix Hud.hpp; leave main.cpp as it is.
// main.cpp makes, with your engine, a device with the pipelineStatisticsQuery feature and your QueryPool of one
// statistics query of kHudStatistics. One command buffer runs a dispatch of 16 groups of 64 inside the query, and no
// draw. It passes when the overlay shows 1024 compute invocations and 0 vertex invocations, and the validation layer
// said nothing.
#include "Hud.hpp"

#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <Profiling/Queries.hpp>
#include <Shaders/ShaderModule.hpp>

#include <cstdio>
#include <filesystem>
#include <string>

int main(int, char** argv)
{
    FRG::Core::Log::SetLevel(FRG::Core::LogLevel::Warning);   // the engine's progress lines left out; its errors stay
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    auto instance = FRG::Devices::InstanceBuilder().SetApplicationName("fixit81a").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); return 2; }
    static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    features.features.pipelineStatisticsQuery = VK_TRUE;
    auto device = FRG::Devices::DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&features).Build(*instance);
    if (!device) { std::printf("no device with pipelineStatisticsQuery: %s\n", device.GetError().Detail().c_str()); return 2; }
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device->GraphicsQueue().FamilyIndex();
    auto pool = FRG::Commands::CommandPool::Create(*device, pd);
    if (!pool) { std::printf("no command pool\n"); return 2; }
    auto queries = FRG::Profiling::QueryPool::CreateStatistics(*device, 1u, kHudStatistics);
    if (!queries) { std::printf("QueryPool::CreateStatistics: %s\n", queries.GetError().Detail().c_str()); return 1; }
    auto code = FRG::Shaders::LoadShaderCode(folder / "work.comp", FRG::Shaders::ShaderStage::Compute);
    if (!code) { std::printf("work.comp: %s\n", code.GetError().Detail().c_str()); return 1; }
    auto pipeline = FRG::Pipelines::ComputePipelineBuilder().SetShader(*code).Build(*device);
    if (!pipeline) { std::printf("the pipeline: %s\n", pipeline.GetError().Detail().c_str()); return 1; }

    const uint64_t errorsBefore = FRG::Core::ValidationErrorsOnThisThread();
    const auto ran = FRG::Commands::ImmediateSubmit(*device, *pool, [&](VkCommandBuffer cb) {
        queries->Reset(cb);
        queries->Begin(cb, 0u);
        pipeline->Bind(cb);
        vkCmdDispatch(cb, 16u, 1u, 1u);
        queries->End(cb, 0u);
    });
    if (!ran) { std::printf("the dispatch did not run: %s\n", ran.GetError().Detail().c_str()); return 1; }
    auto results = queries->Read();
    if (!results || !(*results)[0]) { std::printf("the query has no answer\n"); return 1; }
    const std::vector<uint64_t>& values = *(*results)[0];
    std::string raw;
    for (const uint64_t v : values) raw += " " + std::to_string(v);
    std::printf("the query's values, as Vulkan wrote them:%s\n", raw.c_str());
    const uint64_t compute = ComputeInvocations(values), vertex = VertexInvocations(values);
    std::printf("the overlay: compute invocations %llu, vertex invocations %llu\n", (unsigned long long)compute,
                (unsigned long long)vertex);
    const uint64_t errors = FRG::Core::ValidationErrorsOnThisThread() - errorsBefore;
    if (compute == 1024u && vertex == 0u && errors == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (compute != 1024u || vertex != 0u) why += "the overlay shows the wrong numbers: 16 groups of 64 are 1024 invocations";
    if (errors) why += std::string(why.empty() ? "" : "; ") + "the validation layer reported errors";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
