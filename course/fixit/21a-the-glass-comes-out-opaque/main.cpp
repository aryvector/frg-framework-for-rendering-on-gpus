// fixit 21a - "Materials that need the same pipeline share one." Run it, read what it reports, and fix MaterialPipelines.hpp.
// main.cpp describes four materials with your GraphicsPipelineBuilder and asks the colleague's table which pipeline each
// one gets. Two of them really are the same pipeline and should share; the other two need pipelines of their own.
#include "MaterialPipelines.hpp"
#include <cstdio>
#include <string>

namespace {
FRG::Pipelines::GraphicsPipelineBuilder Lit(FRG::Pipelines::BlendMode blend, FRG::Pipelines::CullMode cull)
{
    FRG::Pipelines::GraphicsPipelineBuilder b;
    b.AddShader("shaders/lit.vert").AddShader("shaders/lit.frag")
     .AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB, blend)
     .SetDepthFormat(VK_FORMAT_D32_SFLOAT).SetDepthTest(true, VK_COMPARE_OP_LESS)
     .SetCullMode(cull);
    return b;
}
} // namespace

int main()
{
    struct Material { const char* name; FRG::Pipelines::GraphicsPipelineBuilder builder; const char* expected; };
    const Material materials[] = {
        {"stone", Lit(FRG::Pipelines::BlendMode::Opaque, FRG::Pipelines::CullMode::Back), "stone"},
        {"brick", Lit(FRG::Pipelines::BlendMode::Opaque, FRG::Pipelines::CullMode::Back), "stone"},         // the same pipeline as stone
        {"glass", Lit(FRG::Pipelines::BlendMode::AlphaBlend, FRG::Pipelines::CullMode::Back), "glass"},     // blended: a pipeline of its own
        {"leaves", Lit(FRG::Pipelines::BlendMode::Opaque, FRG::Pipelines::CullMode::None), "leaves"},       // both faces: a pipeline of its own
    };
    MaterialPipelines table;
    bool ok = true;
    for (const Material& m : materials) {
        const std::string& got = table.PipelineFor(m.name, m.builder);
        std::printf("%-7s gets the pipeline built for %-7s expected %s\n", m.name, got.c_str(), m.expected);
        if (got != m.expected) ok = false;
    }
    std::printf("pipelines built: %zu, expected 3\n", table.Built());
    if (table.Built() != 3u) ok = false;
    std::printf(ok ? "PASS\n" : "FAIL\n");
    return ok ? 0 : 1;
}
