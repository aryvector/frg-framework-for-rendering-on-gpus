lesson: 87
title: Transform feedback
emoji: 📼
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each tested.

# Warm-up

One fixit from Lesson 86, about ten minutes. A colleague's depth pyramid, for a renderer that uses reverse-Z, culls the
object seen through a window. Before you open a hint, say which of two depths is the farther under reverse-Z.

@fixit 86a

# Before you start

@outcome
The vertices a draw makes, written into a buffer as the GPU makes them: `VK_EXT_transform_feedback`. A capture keeps
whole primitives only, says through a query what it could not keep, and can be continued, or drawn again, from a
counter the GPU writes itself. Measured first, on the course's GPU: what a capture writes for each topology, what a
buffer too small keeps, a capture resumed and drawn again by its byte count, the rasterizer on and off, and the rules
as the layer checks them. Then `TransformFeedback.cpp`: what the device supports, the counting, the rules as a check,
the commands, and the barrier after a capture.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Vertices written down as they are made {background}

@figure capture

A vertex shader's outputs normally live only as long as it takes to rasterize them. Transform feedback writes them
down as well: an output marked `layout(xfb_buffer = 0, xfb_offset = 0)`, with the buffer's stride declared once,
`layout(xfb_buffer = 0, xfb_stride = 16) out;`, goes into the buffer bound at capture binding 0, vertex after vertex,
between `vkCmdBeginTransformFeedbackEXT` and `vkCmdEndTransformFeedbackEXT`, inside a rendering. It is one way a renderer could keep what a skinning or a deforming shader
made, to draw it again or check it (the extension itself recommends other techniques for that: see At work, at the
end), and it is how translation [[layers]] and tests read exactly what the GPU's vertex stage produced. With the
rasterizer discarding everything, the GPU does the vertex work and nothing else.

This is the shader the tests capture with, `capture.vert`, exactly as `frg/tests/Test87Spirv.hpp` quotes it above the
SPIR-V the tests run:

```
#version 450
// Lesson 87's capture: each vertex written to capture binding 0 as (its index, its instance, 0, 1), 16 bytes; it sits
// on a circle, so strips and fans make real triangles. A point list must write its points' size.
layout(xfb_buffer = 0, xfb_stride = 16) out;
layout(location = 0, xfb_buffer = 0, xfb_offset = 0) out vec4 captured;
void main()
{
    const float a = float(gl_VertexIndex) * 0.7;
    gl_Position = vec4(0.8 * cos(a), 0.8 * sin(a), 0.5, 1.0);
    gl_PointSize = 1.0;
    captured = vec4(float(gl_VertexIndex), float(gl_InstanceIndex), 0.0, 1.0);
}
```

- `layout(xfb_buffer = 0, xfb_stride = 16) out;` declares no variable: it says that every vertex takes 16 bytes of
  capture buffer 0.
- `xfb_offset = 0` puts `captured`, a `vec4` of 16 bytes, at the start of each vertex's 16. An output with no
  `xfb_offset` is not captured; `gl_Position` here is not.
- Each vertex writes its own index as a float, so the bytes in the buffer say which vertices were captured, in which
  order: the measurements below read them back.

What it writes is primitives, not the draw's vertices: "Individual lines or triangles of a strip or fan primitive will
be extracted and recorded separately", and "Incomplete primitives are not recorded."

## Step 2 · Measured: what a capture writes {background}

A vertex shader that captures each vertex's index, 16 bytes a vertex, into a buffer of 256 bytes whose every byte was
0xFF first; the rasterizer discarding (`renders/measure87.cpp`, run by `renders/make.sh`; everything it printed is in
`renders/make.out`). Every measurement of Steps 2 to 6 was made with validation layer 1.4.357 on lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318), which is "the course's GPU" below; the program's own messenger returns `VK_FALSE`, so
the layer reports and every call goes on:

@terminal renders/make.out 1-35

@figure strips

- **Lists**: 6 vertices of a triangle list wrote 6; 7 wrote 6 too. The seventh makes no triangle, so it is not
  written.
- **Strips and fans are taken apart**: a strip of 5 vertices wrote 9, three triangles of three; a fan of 5 the same;
  a line strip of 4, three lines, 6 vertices. A buffer sized for the draw's 5 vertices would have been too small.
- **The order**: each triangle came out in exactly the order Lesson 22's `PrimitiveVertices` lists it: the strip's
  second triangle `1 3 2`, the fan's shared vertex last. The specification lets a GPU start each triangle at any of its
  vertices: "When the transformFeedbackPreservesProvokingVertex feature is not enabled, implementations may write out
  any vertex within the primitive first, but all subsequent vertices for that primitive must be written out in a
  consistent winding order" (the specification, Vulkan-Docs 1.4.357). That feature belongs to `VK_EXT_provoking_vertex`, and FRG does not enable it, so a test of the
  order must accept a triangle turned round.
- **[[Instances]]** are captured one after another, each whole: instance 0's triangle, then instance 1's (written
  `vertex/instance` when the instance is not 0, so `0/1` is vertex 0 of instance 1). This is measured here and not
  tested: FRG has no count for instanced captures.

## Step 3 · Measured: a buffer too small, and the query {background}

Three triangles, 9 vertices, into a binding of 100 bytes: room for 6.25 vertices. Around the draw, two queries of the
type `VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT`, one of stream 0 and one of stream 1; at the end, the capture's byte
count written to a counter buffer. A stream is one of the numbered outputs a geometry shader may send its vertices to
(the course's GPU has 4, Step 2); a vertex shader has only stream 0:

@terminal renders/make.out 36-43

@figure fit

Two triangles were written, 96 bytes, and nothing of the third: not the 4 bytes that would have fitted, not one of
its vertices. Nothing failed and the layer said nothing. The only report is the query, whose two values are the
primitives written, 2, and the primitives needed, 3: a capture that may run out of room must compare them. The query
of stream 1 said 0 and 0: a vertex shader writes stream 0 only (more streams come from a geometry shader), and a
query counts its own stream.

## Step 4 · Measured: a capture continued, and drawn again {background}

Two captures into the same buffer, in two renderings: 6 vertices, the capture's end writing its byte count to a
counter buffer; then 3 more (vertices 6 to 8), begun from that counter, or begun without it. Then 9 vertices captured
and drawn again as points by `vkCmdDrawIndirectByteCountEXT`, which takes its vertex count from the counter; a second
shader captures what each drawn vertex read, plus 100:

@terminal renders/make.out 44-59

@terminal renders/make.out 60-92

@figure resume

- **Resumed from the counter**, the second capture appended: 0 to 8, and a counter of 144. Begun without it, it wrote
  from the start again, over vertices 0 to 2, and its counter said 48, its own bytes.
- **The barrier.** The specification says "a [[pipeline]] barrier is required between the calls to
  vkCmdEndTransformFeedbackEXT and vkCmdBeginTransformFeedbackEXT, with VK_PIPELINE_STAGE_TRANSFORM_FEEDBACK_BIT_EXT as
  the source and destination stages, VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT as the source access and
  VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT as the destination access" (the specification,
  Vulkan-Docs 1.4.357, where it describes `vkCmdBeginTransformFeedbackEXT`). Without one, the course's GPU appended the same, and the layer, synchronization
  validation on, said nothing: as in Lesson 84, Step 4, that silence is no proof, and the barrier stays.
- **The draw by byte count** drew 9 vertices from a counter of 144 and a stride of 16; 8 with a `counterOffset` of
  16 (vertices 0 to 7: the offset shortens the count, it does not move the start); 7 with a stride of 20 (144 / 20
  rounded down); 0 with an offset of 144. The specification's formula is
  `vertexCount = floor(max(0, (counter - counterOffset)) / vertexStride)`, where `counter` stands for the value read
  from the counter buffer (the specification writes `*counterBufferPtr`), and it adds: "The effective firstVertex is
  zero".
- **An offset past the counter**, 160, drew 9 vertices on the course's GPU, where the formula gives 0. That is the GPU
  not following the specification, measured here and not on any other GPU. FRG follows the formula, and keeps
  its offsets below the counter.
- **Every offset not 0**: the capture bound from byte 16 of its buffer, its counter written at byte 4 of the counter
  buffer, resumed from there. The 16 bytes before the binding were not touched, the 9 vertices came after them, and
  the counter said 144, not 160: it counts from the binding's start, not the buffer's. That is the specification's
  rule (1.4.357), not only this GPU's: what an end writes is "the byte offset from the start of the transform feedback
  buffer binding where the next vertex data would be written". Drawn again from that counter with a `counterOffset` of
  16 and the vertices bound from byte 32, the draw read 8 vertices, 1 to 8: the 8 is the offset's doing, the start at
  vertex 1 is the vertex buffer's binding.

The barrier before the draw by byte count, four ways: naming the counter's read as
`VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT`, as `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`, not naming it, and
no barrier at all:

@terminal renders/make.out 93-110

All four drew the same 9 vertices and the layer said nothing, even with no barrier: what the layer checks here cannot
say which read the draw makes. The specification's list of accesses does (Vulkan-Docs 1.4.357, under
`VkAccessFlagBits`): `VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT` is a counter "read when
vkCmdBeginTransformFeedbackEXT executes", the resume; `VK_ACCESS_INDIRECT_COMMAND_READ_BIT` is "indirect command data
read as part of an indirect build, trace, drawing or dispatching command", and the draw by byte count is an indirect
drawing command. Step 13's barrier names both.

## Step 5 · Measured: the rasterizer on and off {background}

Two triangles covering a 32 x 32 target, captured with a fragment shader that writes white, then with the rasterizer
discarding; both pipelines made for one colour attachment, and each drawn in a rendering of its own, with that attachment
cleared to 0:

@terminal renders/make.out 111-122

The capture was the same both times; the pixels were 1,024 and 0. A capture does not depend on the rasterizer at all.

The layer (1.4.357) reported one thing, for the pipeline that discards: `VUID-vkCmdDraw-colorAttachmentCount-06179`,
in its own words "Currently bound VkPipeline 0x880000000088 was created with
VkPipelineRenderingCreateInfo::colorAttachmentCount (0) which must be equal to VkRenderingInfo::colorAttachmentCount
(1)" (`renders/words.out`; the handle's number differs from run to run). The program made that pipeline for one
colour attachment, and the layer counted none. The specification (1.4.357) asks for a pipeline's fragment output state, where
`VkPipelineRenderingCreateInfo`'s colour formats belong, when `rasterizerDiscardEnable` is `VK_FALSE` (or is set
dynamically). A pipeline made to discard needs none, and this layer then counts no colour attachment for it, whatever
it was made with: it belongs in a rendering with none. This program lets every call through after a report (its messenger
returns `VK_FALSE`), so the draw ran; under the tests, the layer's report stops the call.

So a pipeline that only captures needs no fragment shader and no attachment, and its rendering none either: Step 2's
captures had neither (a pipeline of one vertex shader, a rendering with no attachment), and the layer said nothing.

## Step 6 · Measured: the rules {background}

Each rule broken once, recorded and never submitted, the layer (1.4.357) watching. The program lets every call through
after a report (its messenger returns `VK_FALSE`), so a case can show what the layer said next; under the tests, the
layer's report stops the call:

@terminal renders/make.out 123-164

- **The binding**: the buffer's usage (02360); its offset a multiple of 4 (02359) and below its size (02358); a size,
  if not `VK_WHOLE_SIZE`, no further than the buffer's end from the offset, which a size larger than the whole buffer
  breaks too (02363); the binding below `maxTransformFeedbackBuffers` (02356, and 02357 for the count).
- **A counter buffer**: its own usage (02372), and room for its 4 bytes at the offset (02378).
- **The order**: begun once (02367), ended only while it is active (02375: the case ended one that was never begun), nothing bound while it is active (02365), and only inside a
  rendering: begun outside one, the layer reported the begin, and then the end, each with its `renderpass` rule, "This
  command must only be called inside of a render pass instance".
- **The rendering ended while capturing**: `VUID-vkCmdEndRendering-None-06781`, "This command must not be recorded when
  transform feedback is active".
- **What the layer did not report**: a counter buffer made without
  `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`, read by a draw by byte count, though the 1.4.357 registry has that rule,
  `VUID-vkCmdDrawIndirectByteCountEXT-counterBuffer-02290`: "counterBuffer must have been created with the
  VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT usage flag set", the usage of a buffer an indirect draw reads its commands from.
  That silence is not a reason to do it; it is only what this layer checked.
- **Not a broken rule**: a capture with no buffer bound. The layer said nothing, and rightly: the specification
  (1.4.357) allows it and says what happens, "Any XfbBuffer emitted that does not output to an active transform
  feedback buffer will not be captured".
- **A pipeline that captures nothing**: begun while such a pipeline was bound, 04128: "The last [[pre-rasterization]]
  shader stage of the bound graphics pipeline must have been declared with the Xfb execution mode".
- **The draw by byte count**: a stride above `maxTransformFeedbackBufferDataStride` (02289), and a counter offset not
  a multiple of 4 (04568).

## Step 7 · What the framework decides {background}

- **Ask first**: the extension, and only with it, its features and limits, as Lesson 84 asked for conditional
  rendering.
- **Count what a capture writes**, from Lesson 22's `PrimitiveCount`: each primitive written whole as 1, 2 or 3
  vertices, whatever it shared in the draw; and how many whole primitives fit in a buffer.
- **The draw by byte count's vertex count as the specification gives it**, not as one GPU draws it.
- **The binding's rules, checked**, each with its VUID, as Lesson 84's predicate was.
- **The commands, loaded**, with one counter, for binding 0: where a capture resumes from and where it writes its count.
- **The barrier after a capture**, to everything that reads one: a vertex input, a counter read by a draw (as an
  indirect command) or by a resumed capture (as a counter), and the host.

# Part 2 · Where the code goes

## Step 8 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Rasterizer/TransformFeedback.cpp` (new) | the support; the counting; the rules; the commands; the barrier | 9 to 13 |

Start the file as frg/src/README.md shows: the [[Rasterizer]] module's `Pch.hpp` first, then the headers it uses; the
definitions inside the module's namespace, `FRG::Rasterizer`, and above it a `using namespace` line for each other
module the file names: Core (`Result`, `Error`) and Devices (`Device`). Lesson 22's `PrimitiveCount`, which Step 10
uses, is in the same module, so it needs no `using` line.

`Rasterizer/TransformFeedback.hpp` is given, with `TransformFeedbackSupport` and `TransformFeedback`. Run
`TestEngine.bat 87` (Linux: `./TestEngine.sh 87`) before writing anything. All 10 tests wait, for fourteen functions:

@terminal sim/step-0.txt 3-26

# Part 3 · Build it

## Step 9 · What the device supports {quick} `TransformFeedbackSupport QueryTransformFeedback(VkPhysicalDevice physical);`

@job
`QueryTransformFeedback`, in the new `frg/src/Rasterizer/TransformFeedback.cpp`, says what a GPU supports of
transform feedback: whether it has `VK_EXT_transform_feedback`, and, if it has, the extension's two features
(`transformFeedback`, and `geometryStreams`: streams other than stream 0, Step 3), its three limits (the number of
capture bindings, the largest size a binding may have, the largest stride) and two properties (whether it has the queries of Step 3 and the draw by byte count of Step 4). It
returns them as a `TransformFeedbackSupport`, the header's structure. It cannot fail.

@idea
1. **The extension, asked for by name.** As `QueryConditionalRendering` did in [Lesson 84](lesson:84#step-7), Step 7:
   `vkEnumerateDeviceExtensionProperties`, called once for the count and once more to fill a list that long, gives
   every extension the GPU has. Whether `VK_EXT_transform_feedback` is in it is the first answer, and everything else
   hangs on it.
2. **Two structures, only with it.** This extension has two structures, not one: its features,
   `VkPhysicalDeviceTransformFeedbackFeaturesEXT`, in the `pNext` of a `VkPhysicalDeviceFeatures2` that
   `vkGetPhysicalDeviceFeatures2` fills; its limits and properties, `VkPhysicalDeviceTransformFeedbackPropertiesEXT`, in
   the `pNext` of a `VkPhysicalDeviceProperties2` that `vkGetPhysicalDeviceProperties2` fills. Only a GPU with the
   extension knows them, so they are asked for only then ([Lesson 78](lesson:78#step-7), Step 7, the same rule).
3. **Without the extension, the defaults are the answer.** `TransformFeedbackSupport`'s defaults, false and 0, already
   say "none", and `extension` false says that the zeros are no limits at all, not limits the GPU has.
4. **Each member from the field of its name.** Two features, three limits and two properties, each copied from its own
   field. Step 11 checks a binding against `maxBuffers`; the layer checks a draw's stride against
   `maxBufferDataStride` (Step 6); the tests that capture need the queries and the draw.

@plan
1. In `QueryTransformFeedback`, start from a default `TransformFeedbackSupport`: false and 0 everywhere.
2. Ask `vkEnumerateDeviceExtensionProperties` for the GPU's extensions, the count first and then the list. If any name
   is `VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME` (compare with `std::strcmp`), set the support's extension flag; if
   none is, return the support.
3. Make a `VkPhysicalDeviceTransformFeedbackFeaturesEXT` in the `pNext` of a `VkPhysicalDeviceFeatures2`, each with
   its `sType`, and call `vkGetPhysicalDeviceFeatures2` with the GPU and the second.
4. Make a `VkPhysicalDeviceTransformFeedbackPropertiesEXT` in the `pNext` of a `VkPhysicalDeviceProperties2`, each
   with its `sType`, and call `vkGetPhysicalDeviceProperties2` with the GPU and the second.
5. Copy into the support: `transformFeedback` and `geometryStreams` from the features;
   `maxTransformFeedbackBuffers`, `maxTransformFeedbackBufferSize` and `maxTransformFeedbackBufferDataStride` into
   `maxBuffers`, `maxBufferSize` and `maxBufferDataStride`; `transformFeedbackQueries` into `queries` and
   `transformFeedbackDraw` into `draw`. Each `VkBool32` is true when it is `VK_TRUE`. Return the support.

@rules
`extension` is true exactly when `VK_EXT_transform_feedback` is in the GPU's list of extensions | the rest hangs on it. The test lists the GPU's extensions itself and compares; never finding it is caught (`renders/mutations.out`).
the two structures go into the queries only when the GPU has the extension; without it, every feature and property is false and `maxBuffers` is 0 | a structure only for an extension the device has ([Lesson 78](lesson:78#step-7), Step 7). The test expects exactly that on a GPU without the extension. The course's GPU has it, so asking without it passes every test there (`renders/mutations.out`, "(passes)"): checked only by reading it.
`transformFeedback` and `geometryStreams` from `VkPhysicalDeviceTransformFeedbackFeaturesEXT`, each from its own member | the test asks Vulkan for the same structure and compares each. The course's GPU has both (Step 2's device: `transformFeedback 1, geometryStreams 1`), so `geometryStreams` read from `transformFeedback` passes every test there (`renders/mutations.out`, "(passes)"): checked only by reading it.
`maxBuffers`, `maxBufferSize` and `maxBufferDataStride` from `maxTransformFeedbackBuffers`, `maxTransformFeedbackBufferSize` and `maxTransformFeedbackBufferDataStride` of `VkPhysicalDeviceTransformFeedbackPropertiesEXT` | Step 6: the layer checks the binding against `maxTransformFeedbackBuffers` (02356) and the draw's stride against `maxTransformFeedbackBufferDataStride` (02289); Step 11 uses `maxBuffers`. `maxBufferSize` is carried for the caller to read: no rule of the binding command uses it in the 1.4.357 registry (1.3.275's `pSize-02361` did, Step 11). The test compares each; on the course's GPU they are 4, 4294967295 and 512, so a stride read from the buffer size is caught (`renders/mutations.out`).
`queries` from `transformFeedbackQueries` and `draw` from `transformFeedbackDraw` | Steps 3 and 4: the only report of a lost primitive, and the draw from a counter, are each a property a device may lack. The test compares each. The course's GPU has both, so `draw` read from `transformFeedbackQueries` passes every test there (`renders/mutations.out`, "(passes)"): checked only by reading it.
no validation error | the test listens to the layer while it runs and fails on any error. The feature structure without its `sType` is caught (`renders/mutations.out`), but by the comparison, not by the layer: its run (`renders/keep_stype.txt`) shows both features read back false, and no report from layer 1.4.357. No change in this lesson's runs made the layer report here: checked only by reading it.

@checks It needs a GPU; without one it is skipped, and says so.

@hint
Lesson 84's `QueryConditionalRendering` is the same shape, with one structure more. A `VkBool32` becomes a `bool` by
comparing it with `VK_TRUE`.

@pseudo
support = TransformFeedbackSupport{}     (false and 0 everywhere)
if VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME is among
   vkEnumerateDeviceExtensionProperties(physical):
    support.extension = true
if not support.extension: return support

features = { sType ..._TRANSFORM_FEEDBACK_FEATURES_EXT }
vkGetPhysicalDeviceFeatures2(physical, { sType, pNext = &features })
properties = { sType ..._TRANSFORM_FEEDBACK_PROPERTIES_EXT }
vkGetPhysicalDeviceProperties2(physical, { sType, pNext = &properties })

support.transformFeedback   = features.transformFeedback is VK_TRUE
support.geometryStreams     = features.geometryStreams is VK_TRUE
support.maxBuffers          = properties.maxTransformFeedbackBuffers
support.maxBufferSize       = properties.maxTransformFeedbackBufferSize
support.maxBufferDataStride =
    properties.maxTransformFeedbackBufferDataStride
support.queries = properties.transformFeedbackQueries is VK_TRUE
support.draw    = properties.transformFeedbackDraw is VK_TRUE
return support

@mine

@seen

## Step 10 · Counting what a capture writes {think} `uint32_t CapturedVerticesPerPrimitive(VkPrimitiveTopology topology) noexcept;   VkDeviceSize CapturedBytes(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t stride) noexcept;   uint32_t PrimitivesThatFit(VkPrimitiveTopology topology, VkDeviceSize room, uint32_t stride) noexcept;   uint32_t ByteCountVertices(uint32_t counterValue, uint32_t counterOffset, uint32_t vertexStride) noexcept;`

@job
Four counts, no Vulkan call. `CapturedVerticesPerPrimitive`: how many vertices one captured primitive of a topology is
written as. `CapturedBytes`: how many bytes a capture of a draw of `vertexCount` vertices writes, at `stride` bytes a
vertex. `PrimitivesThatFit`: how many whole primitives fit in `room` bytes. `ByteCountVertices`: the vertex count that
`vkCmdDrawIndirectByteCountEXT` draws from a counter, as the specification gives it.

@idea
1. **Primitives, not the draw's vertices.** A capture writes each primitive whole (Step 1): a strip of 5 vertices
   makes 3 triangles, written as 9 vertices. So the first count is how many vertices one captured primitive is written
   as: 1 for a point, 2 for a line, 3 for a triangle, whatever the draw shared. Lesson 22's `VerticesPerPrimitive`
   ([Lesson 22](lesson:22#step-8), Step 8) is not this count: it gives 4 and 6 for the adjacency topologies, which FRG
   does not capture. Here those, and patches, are 0: Step 2 measured none, and no number is better than a guessed one.
2. **The bytes.** `PrimitiveCount` (Lesson 22, Step 8) gives how many primitives a draw of so many vertices makes: a
   list rounds down, a strip or a fan shares vertices, too few make none. Times the vertices each is written as, times
   the stride.
3. **The trap of size.** The counts are 32-bit numbers and the bytes can pass 4 GiB: 4,294,967,295 points at 512 bytes
   each. A product made in 32 bits wraps before it is widened, and the first product can wrap already: a strip of
   4,294,967,295 vertices is 4,294,967,293 triangles, and times 3 that is past 32 bits. So the product is made in 64
   bits from its first factor.
4. **What fits.** The room divided by one primitive's bytes, rounded down: a primitive that does not fit is not written
   at all (Step 3: three triangles into 100 bytes wrote two). A primitive of 0 bytes (a stride of 0, or a topology not
   captured) fits nothing, and is never divided by. The quotient is 64 bits and the answer 32: one too large is
   clamped to `0xFFFFFFFF`, never cut, because 2^40 cut to 32 bits is 0, "nothing fits".
5. **The draw by byte count: the specification's formula.** Step 4's
   `floor(max(0, (counter - counterOffset)) / vertexStride)`. Its `max(0, ...)` is the other trap: on unsigned numbers
   the subtraction wraps to a huge count instead of going below 0, so the offset is compared with the counter first;
   and a stride of 0 is 0, not a division. It is the formula, not the course's GPU, that FRG follows: with an offset of
   160 past a counter of 144, that GPU drew 9 vertices where the formula gives 0 (Step 4). All four only compute and
   cannot fail, which is why the header declares them `noexcept`.

@figure strips

@plan
1. `CapturedVerticesPerPrimitive`: a switch on the topology, returning `1u` for `VK_PRIMITIVE_TOPOLOGY_POINT_LIST`,
   `2u` for the line list and the line strip, `3u` for the triangle list, strip and fan, and `0u` for every other.
2. `CapturedBytes`: take `PrimitiveCount` of the topology and the vertex count, converted to `VkDeviceSize` before
   anything else; multiply it by `CapturedVerticesPerPrimitive` of the topology and by the stride; return that.
3. `PrimitivesThatFit`: one primitive's bytes are `CapturedVerticesPerPrimitive` times the stride, made in 64 bits. If
   that is 0, return `0u`. Otherwise divide the room by it, and return `0xFFFFFFFFu` if the quotient is larger than
   that, else the quotient as 32 bits.
4. `ByteCountVertices`: if the stride is 0, or the offset is not below the counter, return `0u`; otherwise return the
   counter minus the offset, divided by the stride.

@rules
`CapturedVerticesPerPrimitive` is 1 for a point list, 2 for a line list or strip, 3 for a triangle list, strip or fan | Step 2: each primitive is written whole, whatever it shared in the draw. The test checks each, the triangle list through `CapturedBytes`; a line strip as 1 is caught (`renders/mutations.out`).
any other topology, adjacency and patches, is 0 | the header: "0 for any other topology (adjacency, patches): this engine does not capture those". The test expects 0 for a triangle list with adjacency and a patch list; adjacency as 3 is caught (`renders/mutations.out`).
`CapturedBytes` is `PrimitiveCount(topology, vertexCount)` times `CapturedVerticesPerPrimitive(topology)` times `stride` | Step 2: a strip of 5 makes 3 triangles, and each is written whole: 9 vertices, not 5. The test expects 6 and 7 vertices of a list to write 96 bytes at 16 a vertex, a strip and a fan of 5 144, a line strip of 4 96, 3 points 48, and a strip of 2 vertices, not one triangle yet, 0. The draw's vertices in place of its primitives is caught (`renders/mutations.out`).
`CapturedBytes` is made in 64 bits from the first product | the test "A capture's bytes in 64 bits, and how many whole primitives fit": 4,294,967,295 points at 512 bytes, and a strip of 4,294,967,295 vertices at 16. The whole product in 32 bits, and its first product in 32 bits, are both caught (`renders/mutations.out`).
`PrimitivesThatFit` is `room` divided by one primitive's bytes, `CapturedVerticesPerPrimitive` times `stride`, in 64 bits, rounded down | Step 3: three triangles into 100 bytes wrote two, and nothing of the third. The test expects 2 triangles in 100 bytes and in 96, 0 in 47, and 3 lines in 100. Counting vertices in place of primitives, and counting a part of one, are both caught (`renders/mutations.out`).
`PrimitivesThatFit` is 0 when one primitive's bytes are 0 (a stride of 0, or a topology not captured) | the header: "0 when stride is 0 or the topology is not captured"; no division by 0. The test asks for a stride of 0 and a patch list; without the guard the division by 0 crashes the test run (`renders/mutations.out`, CRASHED; its run, `renders/keep_guard.txt`: "SIGFPE - Floating point error signal", that test failed, and the 11 after it were not run; on Windows, not run here, doctest names this crash "Divide by zero error", `third_party/doctest.h`).
`PrimitivesThatFit` is clamped to `0xFFFFFFFFu` when the quotient does not fit in 32 bits | the header: "Clamped to the largest uint32_t". Cut to 32 bits, 2^40 bytes of points at 1 byte each, 2^40 points, is 0. The test asks for `0xFFFFFFFFu`; the quotient cut is caught (`renders/mutations.out`).
`ByteCountVertices` is 0 when the stride is 0, or when the offset is not below the counter; otherwise `(counterValue - counterOffset) / vertexStride` | the specification's formula (Step 4), whose `max(0, ...)` the unsigned subtraction would skip. The test expects 9, 8 and 7 for Step 4's three draws (an offset of 0 and a stride of 16, an offset of 16, a stride of 20), 0 for an offset of 144 and of 160 in a counter of 144, and 0 for a stride of 0. Without the comparison, and with the offset ignored, are both caught (`renders/mutations.out`).

@checks

@hint
`PrimitiveCount` is in `<Rasterizer/PrimitiveAssembly.hpp>` (Lesson 22, Step 8), which the header already includes.
To make a product 64 bits, convert its first factor: `VkDeviceSize(a) * b * c`. Compare the 64-bit quotient with
`0xFFFFFFFFu` before converting it.

@pseudo
CapturedVerticesPerPrimitive(topology):
    POINT_LIST                              -> 1
    LINE_LIST, LINE_STRIP                   -> 2
    TRIANGLE_LIST, TRIANGLE_STRIP, _FAN     -> 3
    anything else                           -> 0

CapturedBytes(topology, vertexCount, stride):
    return 64-bit(PrimitiveCount(topology, vertexCount))
           * CapturedVerticesPerPrimitive(topology) * stride

PrimitivesThatFit(topology, room, stride):
    primitiveBytes = 64-bit(CapturedVerticesPerPrimitive(topology))
                     * stride
    if primitiveBytes == 0: return 0
    fit = room / primitiveBytes          (whole primitives only)
    return 0xFFFFFFFF if fit > 0xFFFFFFFF else fit as 32 bits

ByteCountVertices(counterValue, counterOffset, vertexStride):
    if vertexStride == 0 or counterOffset >= counterValue: return 0
    return (counterValue - counterOffset) / vertexStride

@mine

@seen

## Step 11 · The rules of a capture buffer {quick} `std::vector<std::string> ValidateCaptureBuffer(const TransformFeedbackSupport& support, uint32_t binding, VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset, VkDeviceSize size);`

@job
`ValidateCaptureBuffer` checks one capture binding before it is recorded: a buffer of `bufferSize` bytes made with
`usage`, bound at capture binding `binding`, from `offset`, `size` bytes (`VK_WHOLE_SIZE`: to the end), on a device
with `support`'s limits. It returns every one of six binding rules that the binding breaks, one string a problem,
each ending with its rule's VUID (Step 6; for a size larger than the whole buffer, 1.3.275's 02362, station 4 below),
and an empty list when nothing is wrong.

@idea
1. **Every rule checked, every problem collected.** As Lesson 84's `ValidatePredicate` did
   ([Lesson 84](lesson:84#step-8), Step 8): the rules do not depend on one another, the layer reports each (Step 6),
   and one problem at a time would hide the next. Each check adds to a list, and none returns early.
2. **The binding.** It must be below `maxBuffers`, the support's count of capture bindings: 4 on the course's GPU, so
   bindings 0 to 3. For binding 4 the layer gave two VUIDs, 02356 (the first binding) and 02357 (the first binding
   plus the count); for one binding they are the same rule, so FRG reports 02356 only.
3. **The buffer's usage, and the offset.** The usage must include `VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT`.
   The offset must be a multiple of 4, and below the buffer's size: "must be less than the size of the corresponding
   element in pBuffers", so an offset at the very end is already wrong.
4. **The size: two rules, one problem.** A size that is not `VK_WHOLE_SIZE` must end inside the buffer. FRG checks it
   as the 1.3.275 registry writes it, in two rules. A size larger than the whole buffer is `pSizes-02362`: "All
   elements of pSizes must be either VK_WHOLE_SIZE, or less than or equal to the size of the corresponding buffer in
   pBuffers". Any other size that runs past the end from the offset is `pOffsets-02363`: "All elements of pOffsets
   plus pSizes, where the pSizes, element is not VK_WHOLE_SIZE, must be less than or equal to the size of the
   corresponding buffer in pBuffers". A size above the whole buffer breaks both, and is one problem, 02362: 02363 is
   asked only when 02362 did not fire. The 1.4.357 registry has 02363 alone, the offset "plus the effective size of
   the element" (the size given, or, for `VK_WHOLE_SIZE`, the buffer's size minus the offset: the specification as
   published now, at docs.vulkan.org), and no 02362; so layer 1.4.357 reported 02363 for a size of 512 in 256 bytes
   (Step 6), where this function says 02362.
5. **The trap: wrapping.** Offset plus size can wrap past 2^64 and look small. So compare the size with what is left
   after the offset, once the offset is known not to be past the end.
6. **What is not checked.** 1.3.275 also had a rule for a size above `maxTransformFeedbackBufferSize`
   (`pSize-02361`); the 1.4.357 registry has none for this command. On the course's GPU that limit is 4294967295, and
   no test reaches it.
7. **Words for a person, then the VUID.** Each problem says what is wrong, with its numbers, and ends with the VUID the
   layer gives it, in brackets.

@plan
1. In `ValidateCaptureBuffer`, start an empty list of problems. Each check below adds one string when its rule is
   broken; none of them returns.
2. If the binding is not below the support's `maxBuffers`, add a problem naming both, ending
   `"(VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)"`.
3. If the usage lacks `VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT`, add one saying so, ending
   `"(VUID-vkCmdBindTransformFeedbackBuffersEXT-pBuffers-02360)"`.
4. If the offset is not a multiple of 4, add one naming it, ending
   `"(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)"`.
5. If the offset is not below the buffer's size, add one naming both, ending
   `"(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02358)"`.
6. If the size is not `VK_WHOLE_SIZE` and is larger than the buffer's size, add one naming both, ending
   `"(VUID-vkCmdBindTransformFeedbackBuffersEXT-pSizes-02362)"`.
7. Otherwise, if the size is not `VK_WHOLE_SIZE`, and either the offset is past the buffer's size or (asked only when
   it is not) the size is larger than the buffer's size minus the offset, add one naming the three, ending
   `"(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02363)"`.
8. Return the list.

@rules
a binding not below `maxBuffers` is a problem ending `(VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)` | Step 6: the layer gave 02356 and 02357; for one binding they are the same rule, so FRG reports 02356 only. The test binds 4 of 4; not checking it, and checking only a binding past the limit, are caught (`renders/mutations.out`).
a usage without `VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT` is a problem ending `(VUID-vkCmdBindTransformFeedbackBuffersEXT-pBuffers-02360)` | Step 6; the test passes a storage buffer, and not checking it is caught (`renders/mutations.out`).
an offset that is not a multiple of 4 is a problem ending `(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)` | Step 6; the test uses an offset of 2, and not checking it is caught (`renders/mutations.out`).
an offset not below `bufferSize` is a problem ending `(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02358)` | "must be less than the size of the corresponding element in pBuffers": an offset at the very end is already wrong. The test uses 256 in 256 bytes; allowing it is caught (`renders/mutations.out`).
a `size` that is not `VK_WHOLE_SIZE` and is larger than `bufferSize` is a problem ending `(VUID-vkCmdBindTransformFeedbackBuffersEXT-pSizes-02362)` | the 1.3.275 registry's rule; the 1.4.357 registry has no such rule, and its layer reported 02363 for this binding (Step 6). The test expects 02362 for 512 bytes in 256, and for a size of nearly 2^64 at offset 8, whose sum with the offset wraps to 0. Not checking it is caught (`renders/mutations.out`).
otherwise, a `size` that is not `VK_WHOLE_SIZE` and runs past the buffer's end from the offset is a problem ending `(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02363)`; the offset plus the size is never computed | 02363, in both registries: the offset plus the size no larger than the buffer (Step 6). The test expects it for 200 bytes from offset 100, and for an offset of nearly 2^64 with a size of 16, which wraps to 8; and not for the size of nearly 2^64 at offset 8, which is 02362 alone. Not checking it, checking the wrapping sum, and checking it after 02362 as well, are each caught (`renders/mutations.out`).
every rule is checked, and the problems are collected | Step 6: the layer reports each; one problem at a time would hide the next. The test expects 4 problems for binding 4, a storage buffer, and an offset of 258 in 256 bytes; stopping at the first problem is caught (`renders/mutations.out`).
a binding by the rules gives an empty list | a check that fires on a correct binding teaches its reader to ignore it. The test binds the whole buffer at binding 0, 4 bytes at offset 252 of binding 3, and 156 bytes from offset 100, exactly to the end; refusing a size that ends exactly at the end is caught (`renders/mutations.out`).
the text before the VUID says what is wrong, with its numbers | it is read by a person. The tests look only for the VUIDs' numbers, so a message without its numbers passes every test (`renders/mutations.out`, "(passes)"): checked only by reading it.

@checks

@hint
The order of the checks is free. In the 02363 check, test `offset > bufferSize` first, so that `bufferSize - offset`
cannot go below 0. `VK_WHOLE_SIZE` is `~0ULL`: compare with it by name, never treat it as a size.

@pseudo
problems = empty list
if binding >= support.maxBuffers:
    add "binding N, with maxTransformFeedbackBuffers M
        (VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)"
if usage lacks TRANSFORM_FEEDBACK_BUFFER_BIT_EXT:
    add "... (VUID-vkCmdBindTransformFeedbackBuffersEXT-pBuffers-02360)"
if offset % 4 != 0:
    add "... (VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)"
if offset >= bufferSize:
    add "... (VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02358)"
if size != VK_WHOLE_SIZE and size > bufferSize:
    add "... (VUID-vkCmdBindTransformFeedbackBuffersEXT-pSizes-02362)"
else if size != VK_WHOLE_SIZE and
        (offset > bufferSize or size > bufferSize - offset):
    add "... (VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02363)"
return problems
("..." is your text: what is wrong, with its numbers)

@mine

@seen

## Step 12 · The commands {quick} `static Core::Result<TransformFeedback> Load(const Devices::Device& device);   void Bind(VkCommandBuffer cmd, uint32_t binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size = VK_WHOLE_SIZE) const;   void Begin(VkCommandBuffer cmd, VkBuffer resumeFrom = VK_NULL_HANDLE, VkDeviceSize resumeOffset = 0u) const;   void End(VkCommandBuffer cmd, VkBuffer counter = VK_NULL_HANDLE, VkDeviceSize counterOffset = 0u) const;   void BeginQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream = 0u) const;   void EndQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream = 0u) const;   void DrawByteCount(VkCommandBuffer cmd, VkBuffer counter, VkDeviceSize counterOffset, uint32_t vertexStride, uint32_t bytesBefore = 0u) const;`

@job
`TransformFeedback::Load` finds the extension's six commands on a device, and fails with `FeatureUnsupported` on a
device made without the extension. The six member functions record them, one each: `Bind` a capture buffer, `Begin` and `End`
a capture (resumed from a counter, or writing one), `BeginQuery` and `EndQuery` a query of one stream, and
`DrawByteCount` a draw whose vertex count comes from a counter. Each is a thin wrapper that fills in the parts of the
Vulkan call FRG always passes the same way.

@idea
1. **Loading: Lesson 84's again, with six commands.** `vkGetDeviceProcAddr`, given the device's handle, returns each
   command by name as a generic function pointer, or null on a device made without the extension, as
   `ConditionalRendering::Load` found its two ([Lesson 84](lesson:84#step-9), Step 9). Any one null is
   `FeatureUnsupported`.
2. **Vulkan's calls take arrays; FRG passes one.** Arrays of bindings, and of counter buffers. FRG binds one buffer a
   call, and keeps one counter, for binding 0: Step 4 showed that the counter says where binding 0's capture got to,
   which is all a resume or a draw by byte count needs. So each wrapper passes an array of one (the address of its own
   parameter), or of none when there is no counter.
3. **Begin and End: with a counter, or without.** Begun without one, a capture starts at the binding's offset, which is
   what a new capture wants; begun from one, it appends where the capture that wrote it ended (Step 4). Ended with one,
   its byte count is written there, at the offset asked for. The count is from the binding's offset, not the buffer's
   start (Step 4: bound from byte 16, 9 vertices made a counter of 144, not 160): nothing to write for that, but it is
   what the tests read back.
4. **The queries: the stream is the index.** `vkCmdBeginQueryIndexedEXT` takes the stream as its index, and a separate
   flags field that is something else (`VK_QUERY_CONTROL_PRECISE_BIT`, for occlusion queries), 0 here. A query counts
   its own stream (Step 3: stream 1's said 0 and 0). `vkCmdBeginQuery` has no stream and counts stream 0 only; the
   indexed form takes any, so one function serves a geometry shader's streams too.
5. **The draw by byte count: two offsets, whose names cross.** `vkCmdDrawIndirectByteCountEXT` takes where the counter
   is in its buffer, which Vulkan calls `counterBufferOffset` and this function `counterOffset`, and how many bytes
   to take off the counter's value before dividing by the stride, which Vulkan calls `counterOffset` and this function
   `bytesBefore`. It draws one instance, `ByteCountVertices` (Step 10) of those numbers. Those bytes shorten the count
   and move nothing: the draw still starts at the first vertex of the bound vertex buffer (Step 4), so a caller who
   wants to start past them binds its vertex buffer further in (Step 4: from byte 32).
6. **The counter's buffer is the caller's.** It needs `VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT` for the
   begin and the end (`VUID-vkCmdBeginTransformFeedbackEXT-pCounterBuffers-02372`, measured in Step 6, and
   `VUID-vkCmdEndTransformFeedbackEXT-pCounterBuffers-02380`), and `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT` for a draw that
   reads it as an indirect command (`VUID-vkCmdDrawIndirectByteCountEXT-counterBuffer-02290`, which layer 1.4.357 did
   not report in Step 6: the rule holds all the same). The tests' counters have both.

@plan
1. In `TransformFeedback::Load`, make a `TransformFeedback`. Ask `vkGetDeviceProcAddr`, with the device's handle, for
   `"vkCmdBindTransformFeedbackBuffersEXT"`, `"vkCmdBeginTransformFeedbackEXT"`, `"vkCmdEndTransformFeedbackEXT"`,
   `"vkCmdBeginQueryIndexedEXT"`, `"vkCmdEndQueryIndexedEXT"` and `"vkCmdDrawIndirectByteCountEXT"`; cast each answer
   to its command's pointer type and keep it in its member, `bind_` to `drawByteCount_`.
2. If any of the six is null, return the error `FeatureUnsupported` with the detail
   `"the device was made without VK_EXT_transform_feedback"`; otherwise return the object.
3. `Bind`: call `bind_` with the command buffer, the binding as the first binding, a count of `1u`, and the addresses of
   the buffer, the offset and the size.
4. `Begin`: when `resumeFrom` is `VK_NULL_HANDLE`, call `begin_` with the command buffer, a first counter buffer of `0u`,
   a count of `0u` and two nulls; otherwise with `0u`, a count of `1u`, and the addresses of `resumeFrom` and
   `resumeOffset`.
5. `End`: the same, with `end_`, `counter` and `counterOffset`.
6. `BeginQuery`: call `beginQuery_` with the command buffer, the pool, the query, flags `0u`, and the stream as the
   index. `EndQuery`: call `endQuery_` with the command buffer, the pool, the query and the stream.
7. `DrawByteCount`: call `drawByteCount_` with the command buffer, an instance count of `1u`, a first instance of `0u`,
   the counter's buffer, `counterOffset` in Vulkan's counter buffer offset, `bytesBefore` in Vulkan's counter offset,
   and the stride.

@rules
`Load` asks `vkGetDeviceProcAddr` for `vkCmdBindTransformFeedbackBuffersEXT`, `vkCmdBeginTransformFeedbackEXT`, `vkCmdEndTransformFeedbackEXT`, `vkCmdBeginQueryIndexedEXT`, `vkCmdEndQueryIndexedEXT` and `vkCmdDrawIndirectByteCountEXT`; any one null is the error `FeatureUnsupported` | the header: "FeatureUnsupported when the device was made without VK_EXT_transform_feedback". The test makes a device without the extension and checks the error's code; no check at all is caught (`renders/mutations.out`).
`Bind` binds one buffer at `binding`, with its `offset` and `size` | the tests bind 100 bytes to see a buffer too small, a buffer from byte 16, and a second buffer at binding 1 that the shader must leave alone. The size, the binding and the offset each ignored are caught (`renders/mutations.out`).
`Begin` without `resumeFrom` passes no counter buffers; with it, one, `resumeFrom` at `resumeOffset`, for counter binding 0 | the header: "With resumeFrom, binding 0 continues where the capture that wrote that counter, at resumeOffset, ended; without it, binding 0 starts at its offset". Step 4: begun from it, a capture appends. The test resumes and expects vertices 0 to 8 in order and a counter of 144, also with the counter at byte 4. Never resuming, and the resume offset ignored, are caught (`renders/mutations.out`).
`End` the same, with `counter` and `counterOffset` | the header: "with counter, binding 0's byte count is written there, at counterOffset". Step 4, every offset not 0: the counter at byte 4, read from byte 4; a resume or a draw that read byte 0 would read another value. The test puts 0 at byte 0 and expects 144 at byte 4 and 0 still at byte 0. The counter never written, and its offset ignored, are caught (`renders/mutations.out`).
`BeginQuery` passes `stream` as the query's index and 0 as its flags; `EndQuery` passes `stream` as the index | the query is per stream (Step 3: stream 1's said 0 and 0), and the flags are something else. The test queries streams 0 and 1 around one draw and expects 2 and 3, then 0 and 0. The query never begun, and the stream passed as the flags, are caught (`renders/mutations.out`).
`DrawByteCount` draws one instance from first instance 0, reading the counter at `counterOffset` of `counter`, with `bytesBefore` as Vulkan's `counterOffset` and `vertexStride` as the stride | the header: it "Records one instance of a draw whose vertex count is ByteCountVertices of the counter at counterOffset of counter, bytesBefore and vertexStride". The test draws with the counter at byte 4, 16 bytes before, and the vertices bound from byte 32, and expects 8 vertices, 1 to 8; the stride and an offset swapped, and both offsets ignored, are caught (`renders/mutations.out`).

@checks It needs a GPU; without one it is skipped, and says so. The tests that record captures pass at Step 13: they
also need its barrier.

@hint
Each pointer type is the command's name with `PFN_` in front, and `Load`, a member, fills the private members of a local
`TransformFeedback`. An array of one is the address of the parameter itself: `&buffer`, `&offset`, `&size`. The order of
`vkCmdDrawIndirectByteCountEXT`'s parameters is `instanceCount`, `firstInstance`, `counterBuffer`,
`counterBufferOffset`, `counterOffset`, `vertexStride`: this function's `counterOffset` is Vulkan's
`counterBufferOffset`.

@pseudo
Load(device):
    out = TransformFeedback{}
    each of the six pointers = vkGetDeviceProcAddr(device.Handle(),
                                  "its command's name"), cast
    if any of the six is null:
        return Error(FeatureUnsupported,
            "the device was made without VK_EXT_transform_feedback")
    return out

Bind(cmd, binding, buffer, offset, size):
    bind_(cmd, firstBinding = binding, count 1,
          &buffer, &offset, &size)
Begin(cmd, resumeFrom, resumeOffset):
    no resumeFrom: begin_(cmd, first counter 0, count 0, null, null)
    else:          begin_(cmd, 0, 1, &resumeFrom, &resumeOffset)
End(cmd, counter, counterOffset):
    the same, with end_, counter and counterOffset
BeginQuery(cmd, pool, query, stream):
    beginQuery_(cmd, pool, query, flags 0, index = stream)
EndQuery(cmd, pool, query, stream):
    endQuery_(cmd, pool, query, index = stream)
DrawByteCount(cmd, counter, counterOffset, vertexStride, bytesBefore):
    drawByteCount_(cmd, instanceCount 1, firstInstance 0,
                   counter, counterOffset, bytesBefore, vertexStride)

@mine

@seen

## Step 13 · The barrier after a capture {think} `void RecordCaptureBarrier(VkCommandBuffer cmd);`

@job
`RecordCaptureBarrier` records, outside any rendering, the barrier after a capture: the capture's writes and its
counter's, made visible to everything that may read them next. That is a vertex input drawing the captured vertices, a
draw by byte count reading the counter, a capture resumed from the counter, another capture writing after this one,
and the CPU reading the results.

@idea
1. **One memory barrier, every reader at once.** After a capture, five kinds of work may use what it wrote: a draw
   that reads the captured vertices, a draw by byte count that reads the counter, a capture resumed from the counter,
   another capture that writes after it, and the CPU. One `VkMemoryBarrier2` names them all in its destination; its
   source is the capture. It goes in a `VkDependencyInfo`, recorded with `vkCmdPipelineBarrier2`, as Lesson 84's
   `RecordPredicateFromOcclusion` recorded its own ([Lesson 84](lesson:84#step-10), Step 10).
2. **The source: the capture's two writes.** Both at the transform feedback stage: the vertices, and, at the capture's
   end, the counter.
3. **The counter has two readers, reading it two ways.** A resumed capture reads it as a counter, when its begin
   executes: the specification asks for exactly this barrier between an end that writes a counter and a begin that
   reads it (Step 4). A draw by byte count reads it as indirect command data, at the stage of indirect commands: it is
   an indirect drawing command, whose read is "command data read from indirect buffers as part of an indirect ... drawing or
   dispatch command", which "occurs in the VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT [[pipeline]] stage" (the
   specification's list of accesses, 1.4.357, under `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`; [Lesson 82](lesson:82#step-4), Step 4 named the same pair). The layer said nothing either way (Step 4),
   so both are named.
4. **The vertices, the next capture, the CPU.** A captured buffer drawn again is a vertex buffer, read as vertex
   attributes; a capture after this one writes again, and two writes in order need a barrier too; and the tests read
   the captures on the CPU after the submit, a host read.
5. **Nothing here sees it missing.** Step 4 measured the counter's two reads making no difference on the course's GPU (the
   resume with and without its barrier, the draw by byte count's barrier four ways), with the layer silent; leaving
   out any one of the other readers passes every test too (`renders/mutations.out`). So each reader is named because the specification says it reads that way, not because a test or
   the layer asks. It is recorded outside any rendering: every capture here ends its rendering first, and the tests
   call it between renderings. Step 4's figure shows where it goes in a resume and a draw.

@figure resume

@plan
1. In `RecordCaptureBarrier`, fill a `VkMemoryBarrier2` with its `sType`.
2. Its source: the stage `VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT`, and the accesses
   `VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT` and `VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT`, joined.
3. Its destination stages, joined: `VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT`,
   `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT`, `VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT` and
   `VK_PIPELINE_STAGE_2_HOST_BIT`.
4. Its destination accesses, joined: `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT`, `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT`,
   `VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT`, the two transform feedback writes of the source again, and
   `VK_ACCESS_2_HOST_READ_BIT`.
5. Put it in a `VkDependencyInfo`, with its `sType`, as its one memory barrier, and record that with
   `vkCmdPipelineBarrier2`.

@rules
the source is `VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT`, with `VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT` and `VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT` | the capture writes the vertices and, at its end, the counter, both at the transform feedback stage. On the course's GPU a barrier with no source passes every test (`renders/mutations.out`, "barrier: no source (passes)"), as Step 4 measured it making no difference here: checked only by reading it.
the counter's read for a resume: `VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT` and `VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT` | Step 4: "a [[pipeline]] barrier is required" between an end that writes a counter and a begin that reads it, "with VK_PIPELINE_STAGE_TRANSFORM_FEEDBACK_BIT_EXT as the source and destination stages, VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT as the source access and VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT as the destination access". Without it every test passes (`renders/mutations.out`, "(passes)"): checked only by reading it.
the counter's read for a draw by byte count: `VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT` and `VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT` | the specification's list of accesses: the draw by byte count is an indirect drawing command, read at the indirect stage; `TRANSFORM_FEEDBACK_COUNTER_READ` is the resumed begin's read only. Without it every test passes (`renders/mutations.out`, "(passes)"): checked only by reading it.
the vertices' read: `VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT` and `VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT` | a captured buffer drawn again is a vertex buffer; the resume test draws its capture again from one. Without it every test passes (`renders/mutations.out`, "(passes)"): checked only by reading it.
the two transform feedback writes again, in the destination | a capture after this one writes after it, and two writes in order need a barrier too. Without them every test passes (`renders/mutations.out`, "(passes)"): checked only by reading it.
`VK_PIPELINE_STAGE_2_HOST_BIT` and `VK_ACCESS_2_HOST_READ_BIT` | the tests read the captures on the CPU after the submit. Without it every test passes (`renders/mutations.out`, "(passes)"): checked only by reading it.

@checks The three tests need a GPU with transform feedback, its queries and its draw; elsewhere they are skipped, and
say so. Two of them need more, and are skipped without it: "A buffer too small ..." queries stream 1, so it needs
`maxTransformFeedbackStreams` of 2 or more (`VUID-vkCmdBeginQueryIndexedEXT-queryType-02339`: the index below that
limit, which is 1 without `geometryStreams`), and "A capture resumed ..." binds capture binding 1, so it needs
`maxTransformFeedbackBuffers` of 2 or more (02356). Neither skip could be seen here: the course's GPU has 4 streams
and 4 bindings (Step 2). They are the first to record captures, so they test Step 12's commands as much as this barrier, which they need
only to exist: they run it after every capture.

@hint
A `VkMemoryBarrier2` in a `VkDependencyInfo`, as in Lesson 84's `RecordPredicateFromOcclusion`: the stages and the
accesses are each one mask, the bits joined with `|`. The stage and access names of Vulkan 1.3 carry a `2` after
`STAGE` and `ACCESS`.

@pseudo
barrier = VkMemoryBarrier2 {
    src stage:  TRANSFORM_FEEDBACK
    src access: TRANSFORM_FEEDBACK_WRITE | TRANSFORM_FEEDBACK_COUNTER_WRITE
    dst stage:  VERTEX_ATTRIBUTE_INPUT | DRAW_INDIRECT
                | TRANSFORM_FEEDBACK | HOST
    dst access: VERTEX_ATTRIBUTE_READ | INDIRECT_COMMAND_READ
                | TRANSFORM_FEEDBACK_COUNTER_READ
                | TRANSFORM_FEEDBACK_WRITE
                | TRANSFORM_FEEDBACK_COUNTER_WRITE
                | HOST_READ }
dependency = VkDependencyInfo { one memory barrier: &barrier }
vkCmdPipelineBarrier2(cmd, &dependency)

@mine

@seen

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 87)
TestEngine.bat 87
REM this lesson and every one before it
TestEngine.bat 87 upto
```

@tests
The support is what Vulkan reports for it | support
Strips and fans are captured as the separate primitives they make | strips
A capture's bytes in 64 bits, and how many whole primitives fit | bytes
A draw by byte count draws what the specification's formula gives | byte count
A capture buffer bound by the rules has no problem | right
Each broken rule of a capture buffer is reported with its VUID | the rules
A device made without the extension has no commands to load | no extension
A strip and a fan are captured as separate triangles, each in its own winding | a strip and a fan
A buffer too small keeps whole primitives, and the query counts the rest | too small
A capture resumed from its counter appends, and is drawn again by its byte count | resumed

**Done when** all 10 pass, and `TestEngine.bat 87 upto` passes too. Five need a GPU, and the last three one with
transform feedback, its queries and its draw; elsewhere they are skipped, and say so. Two of those three also need a
second stream or a second capture binding (Step 13, "What the tests check").

The maintainer made 47 small changes to the reference implementation's code for this lesson, one at a time, and ran
these tests on each (`renders/mutations.py`; its output, `renders/mutations.out`, 14 tests in each run: the 10 here and
the 4 of TestCraft.cpp, linked into every run). Each of the 37 changes that breaks a rule the tests can see was caught:
36 by at least one failing test, and one, Step 10's missing guard against a division by 0, by a crash that stopped the
run (`CRASHED`). The ten marked "(passes)" were not, and the steps say so where their rules are. They cannot be seen
on the course's GPU:

- **Three of `QueryTransformFeedback`'s** (Step 9): the structures asked for without the extension first,
  `transformFeedbackDraw` read from `transformFeedbackQueries`, and `geometryStreams` read from `transformFeedback`.
  The course's GPU has the extension, both features and both properties: a test of them needs a GPU without one.
- **A message without its numbers** (Step 11): the tests look only for the VUIDs.
- **Six of the barrier's** (Step 13): the barrier with no source, or without its counter read, its indirect read, its vertex
  read, its second capture's writes or the host's read. Step 4 measured the barrier making no difference here.

@box At work
The extension says of itself: "The primary purpose of the functionality exposed by this extension is to support
translation [[layers]] from other 3D APIs", and "Unless this is needed for translation, it is recommended that developers
use alternative techniques of using the GPU to process and capture vertex data": a compute shader writes any buffer it
likes. So it meets work in translation [[layers]], which carry OpenGL's transform feedback and Direct3D's stream output
over to Vulkan, and in the tests of drivers and of those [[layers]], where a capture is the exact record of what the
vertex stage produced, to compare with a CPU's.
@end

# Where this shows up next

- [Lesson 88](lesson:88) is the GPU scene representation. Its warm-up is a fixit from this lesson: a colleague sizes
  capture buffers, and a strip of 5 vertices keeps only one of its triangles.
- [Lesson 89](lesson:89#step-7), Step 7, asks a GPU about mesh shaders in the shape of Step 9's `QueryTransformFeedback`:
  two structures, asked for only when the extension is there.
