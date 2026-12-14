// fixit 88a - "Every particle drifts." Run it, read what it reports, and fix Particles.hpp; leave main.cpp as it is.
// main.cpp compares the colleague's C++ Particle with the shader's declaration using your Lesson 88 LayoutStruct and
// CompareLayout, then reads three particles from the bytes C++ wrote, as the shader would: at the stride and the offsets
// your LayoutStruct gives. It passes when nothing is reported and each particle reads back what C++ wrote.
#include "Particles.hpp"

#include <GpuDriven/GpuScene.hpp>

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int main()
{
    using T = FRG::GpuDriven::GlslType;
    const FRG::GpuDriven::StructLayout glsl = FRG::GpuDriven::LayoutStruct({T::Vec3, T::Vec3, T::Float}, FRG::GpuDriven::BlockRules::Std430);
    const std::vector<uint32_t> offsets = {uint32_t(offsetof(colleague::Particle, position)),
                                           uint32_t(offsetof(colleague::Particle, velocity)),
                                           uint32_t(offsetof(colleague::Particle, life))};
    const std::vector<std::string> problems = FRG::GpuDriven::CompareLayout(glsl, offsets, uint32_t(sizeof(colleague::Particle)));
    for (const std::string& p : problems) std::printf("CompareLayout: %s\n", p.c_str());
    const std::vector<colleague::Particle> particles = colleague::MakeParticles(3u);
    const std::vector<unsigned char> bytes(reinterpret_cast<const unsigned char*>(particles.data()),
                                           reinterpret_cast<const unsigned char*>(particles.data()) + sizeof(colleague::Particle) * 3u);
    std::printf("the buffer: %zu bytes; the shader's stride %u: %llu particles\n", bytes.size(), FRG::GpuDriven::ArrayStride(glsl),
                static_cast<unsigned long long>(FRG::GpuDriven::RecordsInBuffer(bytes.size(), glsl)));
    uint32_t wrong = 0u;
    for (uint32_t i = 0; i < 3u; ++i)
    {
        const size_t base = size_t(i) * FRG::GpuDriven::ArrayStride(glsl);
        float up = 0.0f, life = 0.0f;   // past the end of what C++ wrote: nothing is defined; 0 here
        if (base + glsl.members[1].offset + 8u <= bytes.size()) std::memcpy(&up, &bytes[base + glsl.members[1].offset + 4u], 4u);
        if (base + glsl.members[2].offset + 4u <= bytes.size()) std::memcpy(&life, &bytes[base + glsl.members[2].offset], 4u);
        const bool right = up == particles[i].velocity[1] && life == particles[i].life;
        std::printf("particle %u, as the shader reads it: moving up at %g, living %g; C++ wrote %g and %g%s\n", i, up, life,
                    particles[i].velocity[1], particles[i].life, right ? "" : "  (wrong)");
        wrong += right ? 0u : 1u;
    }
    if (problems.empty() && wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %zu %s; %u of 3 particles read wrongly\n", problems.size(), problems.size() == 1u ? "problem" : "problems", wrong);
    return 1;
}
