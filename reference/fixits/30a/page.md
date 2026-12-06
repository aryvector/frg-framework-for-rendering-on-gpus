kind: debug
title: Every particle moves, and the layer objects
whose: a colleague's code

A colleague's particle step gives its compute shader one set: the positions at binding 0, and the step's parameters
at binding 1. Their `MakeParticleLayout`, in `ParticleSets.hpp`, writes the set layout by hand: "The parameters are
small and only read, so they are a uniform buffer." Every particle moves as it should. `main.cpp` moves 1000
particles one step on your Lesson 30 engine with the validation layer on, writing each descriptor as the type its
binding has in the set layout, and passes only when every particle has moved and the layer reports nothing. It prints
your engine's log without the time and the file and line of each record, so your run reads like the one below. It builds
on your Lesson 30, so FixIt runs it only once `TestEngine.bat 30` has passed. Fix `ParticleSets.hpp`; leave `main.cpp` as
it is.

@output
All 1000 particles move by the step, and the validation layer reports one error, when the pipeline is made:
VUID-VkComputePipelineCreateInfo-layout-07990, set 0 binding 1 is a uniform buffer in the set layout and a storage
buffer in the shader.

@hint1
Lesson 30, Step 3: a set layout that disagrees with its shader. Read the shader's declarations at the top of
`main.cpp`, binding by binding, against the colleague's `AddBinding` lines.

@hint2
The shader declares binding 1 as `readonly buffer Params`: a storage buffer that the shader only reads, not a uniform
buffer. The set layout says uniform buffer, so the pipeline is made for a set it does not match (VUID 07990). That the
particles still move on the course's GPU is no promise for any other. Lesson 30, Step 7: the colleague's function is
already given the shader's words.

@answer
```
inline FRG::Core::Result<FRG::Descriptors::DescriptorSetLayout> MakeParticleLayout(const FRG::Devices::Device& device, std::span<const uint32_t> shader)
{
    auto reflected = FRG::Shaders::ReflectSpirv(shader);
    if (!reflected)
        return reflected.GetError();
    return FRG::Descriptors::DescriptorSetLayoutBuilder().AddFromReflection(*reflected, 0u).SetDebugName("particles").Build(device);
}
```

The set layout made from the shader (Lesson 30, Step 15) says what the shader says: binding 1 a storage buffer, as
`readonly buffer` declares it. Changing `UNIFORM_BUFFER` to `STORAGE_BUFFER` by hand passes too, until the next time
someone changes the shader and not the C++, which is how a set layout comes to say uniform buffer for a binding
the shader declares as a `buffer`.
