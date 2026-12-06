// ParticleSets.hpp - a colleague's code. The set layout the particle step's compute shader is given.
// "Set 0: the positions, then the step's parameters." Made from the shader itself, so it says what the shader says.
#pragma once
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <cstdint>
#include <span>

inline FRG::Core::Result<FRG::Descriptors::DescriptorSetLayout> MakeParticleLayout(const FRG::Devices::Device& device, std::span<const uint32_t> shader)
{
    auto reflected = FRG::Shaders::ReflectSpirv(shader);
    if (!reflected)
        return reflected.GetError();
    return FRG::Descriptors::DescriptorSetLayoutBuilder().AddFromReflection(*reflected, 0u).SetDebugName("particles").Build(device);
}
