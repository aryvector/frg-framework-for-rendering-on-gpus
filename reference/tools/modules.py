"""The engine's modules (agreed 11 November): each header's module folder, under frg/include/ and frg/src/.
An app includes <Module/Header.hpp>, or <Module.hpp> for the whole module (the umbrella beside the folder), or <Frg.hpp>
for everything.
"Resources", not "Memory": on Windows, whose file names ignore case, a folder Memory/ on the include path could be
found for #include <memory>."""
MODULES = {
    'Core': ['UniqueHandle', 'Result', 'Flags', 'Log', 'ApiVersion', 'VkNames', 'Arguments'],
    'Device': ['Instance', 'Extensions', 'PhysicalDevice', 'Device', 'FeatureChain', 'Queues', 'LayerTools', 'Diagnostics'],
    'Resources': ['MemoryAllocator', 'Buffer', 'Image', 'ImageView', 'Sampler', 'Sparse', 'Streaming', 'ExternalMemory'],
    'Formats': ['Formats', 'FormatTable', 'FormatSupport', 'Compressed'],
    'Commands': ['Command', 'CommandPoolSet', 'Secondary', 'Sync', 'Events', 'Queries', 'Timestamps', 'CommandTally',
                 'ConditionalRendering', 'IndirectCommands'],
    'Descriptors': ['DescriptorSetLayout', 'DescriptorCommands', 'BindlessIndex', 'BindlessTable', 'Robustness'],
    'ShaderProcessor': ['ShaderModule', 'SpirvReflection', 'ShaderObjects', 'PipelineVariants'],
    'Pipelines': ['Pipeline', 'GraphicsPipelineBuilder', 'Compute', 'DynamicState', 'Rasterization', 'PrimitiveAssembly',
                  'Clipping', 'LinesAndPoints', 'Multisample', 'ConservativeRasterization', 'TransformFeedback'],
    'Rendering': ['RenderPass', 'RenderTargets', 'RenderGraph', 'FramePlan', 'FrameRing', 'Swapchain', 'SceneUpdate',
                  'GpuScene', 'DrawGeneration'],
    'Meshlets': ['Meshlets', 'MeshletStats', 'MeshPipeline'],
    'RayTracing': ['AccelerationInputs', 'AsMemory', 'RtPipelineBuilder', 'ShaderBindingTable', 'HitRecordPlan',
                   'HybridFrame', 'ShadowRays', 'TraceBudget'],
    'PathTracing': ['PathTracer', 'Accumulation', 'Random', 'LowDiscrepancy', 'Reservoir', 'ReservoirValidation', 'Denoiser'],
}
MODULE_OF = {h: m for m, hs in MODULES.items() for h in hs}

def path_of(header):
    """'ShadowRays' -> 'RayTracing/ShadowRays.hpp'; 'Frg' -> 'Frg.hpp'."""
    return 'Frg.hpp' if header == 'Frg' else f'{MODULE_OF[header]}/{header}.hpp'
