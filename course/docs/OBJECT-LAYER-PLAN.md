# The object layer: which lesson teaches and tests each function

**Done, 28 September; kept as a record.** Every row below was taught or commented and tested that day, and the closing
guard, `tools/check_object_layer.py`, is a step of `tools/check_pages.py`. The counts and the **(neither)** marks are the
state before that work. Lesson numbers are today's (`RENUMBERING.md`). Where each function is taught now is on its
lesson's page.

Made for item 6 (28 September), when placing GPU tests found 140 object-layer functions named on no lesson page, and `Sync.hpp` and
`Command.hpp` with no teaching lesson at all. Every public function in the object-layer headers is listed once, with the lesson that
teaches and tests it. **Page**: named on that lesson's page today. **Comment**: documented by a comment in its header. A function with
neither is taught in a new section of the lesson (core functions) or given a header comment (plain setters and accessors).

Placement rules: a header belongs to the lesson named after it; `Command.hpp` and `Sync.hpp` are split by first need — fences, command
pools and `ImmediateSubmit` in 15 (staging is the first submission), binary semaphores in 36 (acquire and present), timeline semaphores,
`SubmitBuilder` and command-buffer states in 59; `DescriptorWriter` in 31, `PipelineCache` in 47, `ComputePipelineBuilder` in 55; anything
an app needs comes before Lesson 56, where the apps begin.

**Moved, 28 September: `Instance::Create`, `InstanceBuilder::Build` and the instance's four accessors are written and tested in Lesson 10,
not 05.** `Create` returns a `Result` and checks every call with `FRG_CHECK`, and both are Lesson 10's — a Lesson 05 learner could not write
it. The lesson-order walk proved it: tests for them in Lesson 05 were 14 faults. Lesson 05 keeps the concepts and points ahead; Lesson 10
teaches creation step by step (tests in `Test10Creation.cpp`). **`Device::Create`, `DeviceBuilder::Build`, the device's accessors and
helpers, `Queue::WaitIdle` and `DescribePhysicalDevice` moved there too**, for the same reason — done 28 September. `Queue::Submit` is tested in
Lesson 15, with the first submission.

**Progress**: done — the instance and the device (taught and tested in Lesson 10), Lesson 11 (the allocator), Lesson 15 (fences, command
pools, ImmediateSubmit, Queue::Submit, buffers, staging), Lesson 21 (shader modules, pipelines, judged by their pixels), Lesson 26 (images, TransitionImage, samplers), Lessons 30 and 31 (layouts, the allocator — now counting for itself — and writes), Lessons 42 and 47 (the bindless table, the pipeline cache), Lessons 55 and 59 (compute pipelines, timelines, submission, command-buffer states), Lesson 36 (surfaces, the swapchain, frames), Lesson 119 (the ray tracing pipeline builder). **All fourteen done.** The closing guard followed the same day (STATUS.md,
"Item 6 closed"). **Correction**: `SemaphoreBuilder` and `MakeSemaphoreCreateInfo` are
Lesson 36's, with the semaphores — the placement script matched the class name `Semaphore` only and put the builder in 15.
**Two headers the plan missed**, found by listing every reference function that calls Vulkan and the header declaring it (17 headers; 15
were in the plan): `Extensions.hpp` — `EnumerateInstanceExtensions`, `EnumerateInstanceLayers` — tested with the instance in Lesson 10;
`ShaderModule.hpp` — `ShaderModule::Create`, `FromFile` — Lesson 21's, with the pipelines.

| Lesson | Functions | Named on the page | Header comment only | Neither (to teach or comment) |
|---|---|---|---|---|
| 5 · The log and the instance | 23 | 10 | 2 | 11 |
| 6 · Device and features | 44 | 13 | 6 | 25 |
| 11 · The memory allocator | 18 | 10 | 5 | 3 |
| 15 · Buffers and staging | 49 | 20 | 6 | 23 |
| 21 · The pipeline builder | 66 | 24 | 4 | 38 |
| 26 · Images and layouts | 56 | 20 | 10 | 26 |
| 30 · Descriptors | 27 | 15 | 2 | 10 |
| 31 · Descriptor writes | 10 | 0 | 1 | 9 |
| 36 · The swapchain | 41 | 14 | 5 | 22 |
| 42 · The bindless table | 9 | 3 | 1 | 5 |
| 47 · Pipeline caching | 4 | 0 | 1 | 3 |
| 55 · Compute pipelines | 15 | 7 | 1 | 7 |
| 59 · Multi-queue submission | 34 | 11 | 7 | 16 |
| 119 · The ray tracing pipeline builder | 18 | 9 | 0 | 9 |

## Lesson 5 · The log and the instance

- `Instance.hpp` · (free functions): `LogLevelFor`
- `Instance.hpp` · Instance: `Create`, `Handle` **(neither)**, `NegotiatedVersion` **(neither)**, `HasExtension` **(neither)**, `EnumeratePhysicalDevices` **(neither)**
- `Instance.hpp` · InstanceBuilder: `SetApplicationName`, `SetApplicationVersion`, `SetEngineName` **(neither)**, `SetEngineVersion` **(neither)**, `SetDesiredApiVersion` **(neither)**, `SetMinimumApiVersion` **(neither)**, `AddRequiredExtension`, `AddOptionalExtension` (comment), `AddRequiredLayer` **(neither)**, `AddOptionalLayer` **(neither)**, `SetValidation`, `SetMessageSeverities` **(neither)**, `SetDebugCallback` (comment), `AddFlags`, `AddExtensionStruct`, `Desc`, `Build`

## Lesson 6 · Device and features

- `Device.hpp` · Device: `Create`, `Handle` **(neither)**, `PhysicalHandle` **(neither)**, `GraphicsQueue` **(neither)**, `EnabledFeatures` **(neither)**, `WaitIdle` **(neither)**, `FindMemoryType` (comment), `FindSupportedFormat` (comment), `FindSupportedDepthFormat` **(neither)**, `Properties` **(neither)**, `MaxUsableSampleCount` **(neither)**
- `Device.hpp` · DeviceBuilder: `SetPhysicalDevice`, `SetSurface`, `SetQueueFamily`, `SetQueuePriority`, `SetMinimumApiVersion` **(neither)**, `SetPresentRequired` **(neither)**, `SetComputeRequired` **(neither)**, `AddRequiredSubgroupOps` (comment), `AddRequiredExtension`, `AddOptionalExtension` (comment), `SetDynamicRendering` **(neither)**, `SetSynchronization2` **(neither)**, `SetTimelineSemaphores` **(neither)**, `SetBufferDeviceAddress`, `SetDescriptorIndexing` (comment), `SetShaderFloat16` **(neither)**, `SetViewportIndexFromVertex` **(neither)**, `SetMultiview` **(neither)**, `SetFeatures`, `AddExtensionStruct`, `Desc` **(neither)**, `Requirements` **(neither)**, `PhysicalDeviceChosen` **(neither)**, `QueueFamilyChosen` **(neither)**, `Build`
- `Device.hpp` · Queue: `Handle` **(neither)**, `FamilyIndex` **(neither)**, `Submit` (comment), `WaitIdle` **(neither)**
- `PhysicalDevice.hpp` · (free functions): `ScoreDevice`, `SelectBestDevice`, `DescribeRejections`, `DescribePhysicalDevice` **(neither)**

## Lesson 11 · The memory allocator

- `MemoryAllocator.hpp` · (free functions): `MakeMemoryAllocateInfo`
- `MemoryAllocator.hpp` · Allocation: `IsValid` **(neither)**
- `MemoryAllocator.hpp` · AllocatorBuilder: `SetBlockSize`, `SetDeviceAddresses`, `AddAllocateFlags` (comment), `AddExtensionStruct` (comment), `Desc` **(neither)**, `Build`
- `MemoryAllocator.hpp` · FreeList: `Take`, `Give`, `LargestFree`, `TotalFree`, `RangeCount`
- `MemoryAllocator.hpp` · MemoryAllocator: `Create` (comment), `Allocate` (comment), `Free` (comment), `Stats`, `TrimEmptyBlocks` **(neither)**

## Lesson 15 · Buffers and staging

- `Buffer.hpp` · (free functions): `MakeBufferCreateInfo`, `ChooseUploadPath`, `StageUpload`
- `Buffer.hpp` · Buffer: `Create`, `Handle` **(neither)**, `Size` **(neither)**, `IsHostVisible` **(neither)**, `Write`, `MappedData` **(neither)**, `DeviceAddress` **(neither)**
- `Buffer.hpp` · BufferBuilder: `SetSize`, `AddUsage`, `SetMemory`, `SetDebugName`, `AddFlags` (comment), `AddQueueFamily`, `AddExtensionStruct` (comment), `Desc` **(neither)**, `Build`
- `Buffer.hpp` · StagingRing: `Allocate`, `EndFrame`, `Capacity` **(neither)**, `InUse`
- `Command.hpp` · (free functions): `MakeCommandPoolCreateInfo` **(neither)**, `MakeCommandBufferAllocateInfo` **(neither)**, `MakeCommandBufferBeginInfo` **(neither)**, `ImmediateSubmit` (comment)
- `Command.hpp` · CommandPool: `Create`, `Handle` **(neither)**, `AllocatePrimary` **(neither)**, `AllocateSecondary` **(neither)**, `Reset` (comment)
- `Sync.hpp` · (free functions): `MakeFenceCreateInfo` **(neither)**, `MakeSemaphoreCreateInfo` (comment), `MakeSubmitInfo` **(neither)**
- `Sync.hpp` · Fence: `Create`, `Handle` **(neither)**, `Wait` (comment), `Reset` **(neither)**, `IsSignalled` **(neither)**
- `Sync.hpp` · FenceBuilder: `SetSignalled` **(neither)**, `AddExtensionStruct` **(neither)**, `SetDebugName`, `Desc` **(neither)**, `Build`
- `Sync.hpp` · SemaphoreBuilder: `AddExtensionStruct` **(neither)**, `SetDebugName`, `Desc` **(neither)**, `Build`

## Lesson 21 · The pipeline builder

- `GraphicsPipelineBuilder.hpp` · (free functions): `BlendStateFor` **(neither)**, `AssembleGraphicsPipeline`, `DescribePipeline`, `MakeComputePipelineCreateInfo` **(neither)**
- `GraphicsPipelineBuilder.hpp` · ColorAttachmentDesc: `BlendStateFor` **(neither)**
- `GraphicsPipelineBuilder.hpp` · GraphicsPipelineBuilder: `AddShader`, `SetEntryPoint`, `SetSpecialization` **(neither)**, `SetPatchControlPoints` (comment), `AddVertexBinding`, `AddVertexAttribute`, `AddVertexLayoutFromReflection` **(neither)**, `SetTopology` **(neither)**, `SetPrimitiveRestart` **(neither)**, `SetPolygonMode` **(neither)**, `SetCullMode`, `SetFrontFace` **(neither)**, `SetLineWidth` **(neither)**, `SetDepthBias` **(neither)**, `SetDepthClamp` **(neither)**, `SetRasterizerDiscard` **(neither)**, `SetViewportCount` **(neither)**, `SetRasterizationState`, `SetSampleCount` **(neither)**, `SetSampleShading` **(neither)**, `SetSampleMask` **(neither)**, `SetAlphaToCoverage` **(neither)**, `SetAlphaToOne` **(neither)**, `SetMultisampleState` **(neither)**, `SetDepthTest`, `SetDepthWrite` **(neither)**, `SetDepthFormat`, `SetDepthBoundsTest` **(neither)**, `SetStencilTest`, `SetStencilOps`, `SetStencilMasks`, `SetStencilFormat` **(neither)**, `SetDepthStencilState` **(neither)**, `AddColorAttachment`, `SetColorFormat` **(neither)**, `SetColorWriteMask` **(neither)**, `SetBlendEquation` **(neither)**, `SetLogicOp` **(neither)**, `SetBlendConstants` **(neither)**, `SetViewMask` (comment), `AddDescriptorSetLayout` **(neither)**, `AddPushConstantRange` **(neither)**, `AddLayoutFromReflection` **(neither)**, `SetLayout`, `AddDynamicState`, `AddFlags`, `SetBasePipeline`, `SetCache` **(neither)**, `SetDebugName` **(neither)**, `AddExtensionStruct`, `Reset`, `Desc`, `Validate`, `Hash`, `Build`
- `Pipeline.hpp` · (free functions): `InspectCache` (comment), `MakePipelineCacheCreateInfo` (comment)
- `Pipeline.hpp` · Pipeline: `Handle` **(neither)**, `Layout` **(neither)**, `BindPoint` **(neither)**, `Bind` **(neither)**

## Lesson 26 · Images and layouts

- `Image.hpp` · (free functions): `MakeImageCreateInfo`, `ViewTypeFor`, `MakeImageViewCreateInfo`, `ComputeBarrierMasks`, `MipLevelCount`, `AspectFromFormat`, `TransitionImage` **(neither)**, `BuildOwnershipTransfer` (comment)
- `Image.hpp` · Image: `Create` (comment), `Wrap` **(neither)**, `Handle` **(neither)**, `View` **(neither)**, `Format` **(neither)**, `Extent` **(neither)**, `IsBorrowed` **(neither)**
- `Image.hpp` · ImageBuilder: `SetType` **(neither)**, `SetExtent`, `SetFormat`, `AddUsage`, `SetAspect` **(neither)**, `SetMipLevels` (comment), `SetFullMipChain`, `SetArrayLayers` (comment), `SetSamples` **(neither)**, `SetTiling` **(neither)**, `AddFlags` (comment), `SetInitialLayout` **(neither)**, `SetMemory` **(neither)**, `AddQueueFamily` (comment), `SetViewType` **(neither)**, `SetComponents` **(neither)**, `SetDebugName`, `AddExtensionStruct` (comment), `Desc` **(neither)**, `Build`
- `Sampler.hpp` · (free functions): `MakeSamplerCreateInfo`, `ValidateSampler`
- `Sampler.hpp` · Sampler: `Create` (comment), `Handle` **(neither)**
- `Sampler.hpp` · SamplerBuilder: `SetFilter`, `SetMagFilter` **(neither)**, `SetMinFilter` **(neither)**, `SetMipmapMode` **(neither)**, `SetAddressMode`, `SetAddressModes` **(neither)**, `SetAnisotropy` (comment), `SetLodBias` **(neither)**, `SetLodRange` (comment), `SetCompare`, `SetBorderColor`, `SetUnnormalizedCoordinates` **(neither)**, `AddFlags` **(neither)**, `SetDebugName`, `AddExtensionStruct` **(neither)**, `Desc` **(neither)**, `Build`

## Lesson 30 · Descriptors

- `DescriptorSetLayout.hpp` · (free functions): `ComputePoolRequirements`, `AssembleDescriptorSetLayout`, `ValidateDescriptorSetLayout`, `MakeDescriptorPoolSizes`, `ValidateDescriptorWrites` **(neither)**
- `DescriptorSetLayout.hpp` · DescriptorAllocator: `Create` (comment), `Allocate`, `ResetPools` **(neither)**
- `DescriptorSetLayout.hpp` · DescriptorAllocatorBuilder: `SetSetsPerPool` (comment), `SetDescriptorsPerSet`, `AddFlags`, `AddExtensionStruct` **(neither)**, `Desc` **(neither)**, `Build`
- `DescriptorSetLayout.hpp` · DescriptorSetLayout: `Handle` **(neither)**, `Bindings`
- `DescriptorSetLayout.hpp` · DescriptorSetLayoutBuilder: `AddBinding`, `AddFromReflection` **(neither)**, `SetBindingFlags`, `SetImmutableSamplers`, `AddFlags`, `AddExtensionStruct` **(neither)**, `SetDebugName` **(neither)**, `Desc` **(neither)**, `Validate` **(neither)**, `ValidateDescriptorSetLayout`, `Build`

## Lesson 31 · Descriptor writes

- `DescriptorSetLayout.hpp` · DescriptorWriter: `WriteImage` **(neither)**, `WriteImages` **(neither)**, `WriteBuffer` **(neither)**, `WriteBuffers` **(neither)**, `WriteTexelBuffer` **(neither)**, `WriteAccelerationStructure` **(neither)**, `MakeWrites` **(neither)**, `Planned` **(neither)**, `Update` (comment), `Reset` **(neither)**

## Lesson 36 · The swapchain

- `Swapchain.hpp` · (free functions): `ChooseSurfaceFormat`, `ChoosePresentMode`, `ChooseImageCount`, `ChooseExtent`, `ChooseCompositeAlpha` **(neither)**, `PlanSwapchain`, `MakeSwapchainCreateInfo`, `DescribeSwapchain`
- `Swapchain.hpp` · Surface: `Adopt` **(neither)**, `Handle` **(neither)**
- `Swapchain.hpp` · Swapchain: `Create`, `ColorFormat` **(neither)**, `DepthFormat` **(neither)**, `Extent` **(neither)**, `ImageCount` **(neither)**, `BeginFrame` (comment), `EndFrame` (comment), `Recreate` **(neither)**
- `Swapchain.hpp` · SwapchainBuilder: `SetExtent` **(neither)**, `SetFormat`, `AddPresentMode`, `SetImageCount`, `SetFramesInFlight` (comment), `SetDepth` **(neither)**, `AddDepthFormat` **(neither)**, `AddUsage`, `SetCompositeAlpha` **(neither)**, `SetPreTransform` **(neither)**, `SetClipped` **(neither)**, `SetArrayLayers` (comment), `AddFlags` **(neither)**, `AddQueueFamily` (comment), `AddExtensionStruct` **(neither)**, `SetDebugName` **(neither)**, `Desc` **(neither)**, `Build`
- `Sync.hpp` · Semaphore: `Create`, `CreateTimeline` **(neither)**, `Handle` **(neither)**, `IsTimeline` **(neither)**, `WaitValue` **(neither)**

## Lesson 42 · The bindless table

- `BindlessTable.hpp` · (free functions): `RequiredBindingFlags`, `GroupWrites`
- `BindlessTable.hpp` · BindlessTable: `Create` **(neither)**, `Add` (comment), `Remove`, `Handle` **(neither)**, `Capacity` **(neither)**, `Used` **(neither)**, `Layout` **(neither)**

## Lesson 47 · Pipeline caching

- `Pipeline.hpp` · PipelineCache: `Create` **(neither)**, `FromFile` (comment), `Handle` **(neither)**, `SaveToFile` **(neither)**

## Lesson 55 · Compute pipelines

- `GraphicsPipelineBuilder.hpp` · ComputePipelineBuilder: `SetShader` **(neither)**, `SetEntryPoint`, `SetSpecialization` **(neither)**, `AddStageFlags` (comment), `AddDescriptorSetLayout` **(neither)**, `AddPushConstantRange` **(neither)**, `AddLayoutFromReflection` **(neither)**, `SetLayout`, `AddFlags`, `SetCache` **(neither)**, `SetDebugName` **(neither)**, `AddExtensionStruct`, `Reset`, `Desc`, `Build`

## Lesson 59 · Multi-queue submission

- `Command.hpp` · (free functions): `IsLegalTransition` (comment)
- `Command.hpp` · CommandBuffer: `Handle` **(neither)**, `State` **(neither)**, `Begin`, `End` **(neither)**, `MarkSubmitted` **(neither)**, `MarkComplete` **(neither)**
- `Command.hpp` · CommandPoolBuilder: `SetQueueFamily` **(neither)**, `SetResettable` (comment), `SetTransient` (comment), `SetProtected` (comment), `AddFlags` **(neither)**, `AddExtensionStruct`, `SetDebugName` **(neither)**, `Desc` **(neither)**, `Build` **(neither)**
- `Queues.hpp` · (free functions): `FindGraphicsFamily`, `FindAsyncComputeFamily`, `FindTransferFamily`, `NeedsOwnershipTransfer`
- `Sync.hpp` · (free functions): `TimelineWaitIsSatisfiable` (comment)
- `Sync.hpp` · SemaphoreBuilder: `SetTimeline` **(neither)**
- `Sync.hpp` · SubmitBuilder: `AddWait`, `AddCommandBuffer`, `AddSignal`, `AddFlags` **(neither)**, `AddExtensionStruct`, `Desc` **(neither)**, `Submit`
- `Sync.hpp` · TimelineSemaphore: `Create` **(neither)**, `Handle` **(neither)**, `Value` **(neither)**, `WaitFor` (comment), `Signal` (comment)

## Lesson 119 · The ray tracing pipeline builder

- `RtPipelineBuilder.hpp` · (free functions): `IsRayTracingStage` **(neither)**, `AssembleRayTracingPipeline`
- `RtPipelineBuilder.hpp` · RtPipelineBuilder: `AddShader`, `AddGeneralGroup`, `AddTriangleHitGroup`, `AddProceduralHitGroup`, `SetMaxRecursionDepth`, `AddDescriptorSetLayout` **(neither)**, `AddPushConstantRange` **(neither)**, `SetLayout` **(neither)**, `AddDynamicState` **(neither)**, `AddFlags` **(neither)**, `SetCache` **(neither)**, `SetDebugName` **(neither)**, `AddExtensionStruct` **(neither)**, `Desc`, `Validate`, `Build`

