// ParticleSets.hpp - a colleague's code. The set layout the particle step's compute shader is given.
// "Set 0: the positions, then the step's parameters. The parameters are small and only read, so they are a uniform
// buffer. The shader's words are passed in for when we want them; the bindings are simple enough to write by hand."
#pragma once
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <cstdint>
#include <span>

inline FRG::Core::Result<FRG::Descriptors::DescriptorSetLayout> MakeParticleLayout(const FRG::Devices::Device& device, std::span<const uint32_t> shader)
{
    (void)shader;   // not needed yet
    return FRG::Descriptors::DescriptorSetLayoutBuilder()
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)   // positions
        .AddBinding(1u, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)   // step and count
        .SetDebugName("particles")
        .Build(device);
}
