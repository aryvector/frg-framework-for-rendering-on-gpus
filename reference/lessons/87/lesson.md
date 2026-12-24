lesson: 87
title: Transform feedback
emoji: 📼
kind: Engine
shape: 4
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each tested.

# Warm-up

One fixit from Lesson 86, about ten minutes. A colleague's depth pyramid, for a renderer that uses reverse-Z, culls the
object seen through a window. Before you open a hint, say which of two depths is the farther under reverse-Z.

@fixit 86a

# Before you start

@outcome
The vertices a draw makes, written into a buffer as the GPU makes them: `VK_EXT_transform_feedback`. Measured first,
on the course's GPU: what a capture writes for each kind of draw, and what a buffer too small keeps. A capture
continued and drawn again from a count the GPU wrote itself. The rules as the validation layer checks them. Then
`TransformFeedback.cpp`: what the device supports, the counting, the rules as a check, the commands, and the barrier
after a capture.

**Time:** about two hours. Ten minutes of warm-up, forty of reading with measurements, then five steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Vertices written down as they are made {background}

**What it is for.** A vertex shader's outputs normally live only until the rasterizer has used them. **Transform
feedback** writes them into a buffer as well, vertex after vertex, as the GPU makes them. Translation [[layers]] use it
to carry the same thing from OpenGL and Direct3D over to Vulkan, and tests use it to read exactly what the GPU's
vertex stage produced.

**Where it sits.** Between the vertex shader and the rasterizer, after the vertices are cut into points, lines and
triangles ([Lesson 22](lesson:22#step-1), Step 1: primitive assembly):

@figure capture

A capture runs between two commands, `vkCmdBeginTransformFeedbackEXT` and `vkCmdEndTransformFeedbackEXT`, recorded
inside a rendering. What it writes goes to a **capture binding**: a numbered slot, 0, 1, 2 ..., that a buffer is bound
to before the capture begins. With the rasterizer told to discard everything, the GPU does the vertex work and nothing
else.

**One vertex, by bytes.** The shader says what is written and where. This is `capture.vert`, the shader the tests
capture with, as `frg/tests/Test87Spirv.hpp` quotes it above the SPIR-V they run:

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

- `layout(xfb_buffer = 0, xfb_stride = 16) out;` declares no variable. It says each vertex takes 16 bytes of the
  buffer at capture binding 0: its **stride**.
- `xfb_offset = 0` puts `captured`, a `vec4` of 16 bytes, at the start of those 16. An output with no `xfb_offset` is
  not written: `gl_Position` here is not.
- Vertex 4 writes the floats 4, 0, 0, 1 at bytes 64 to 79. So the bytes in the buffer say which vertices were written,
  in which order: every measurement below reads them back.

## Step 2 · Measured: what a capture writes {background}

`capture.vert` into a buffer of 256 bytes whose every byte was 0xFF first, the rasterizer discarding
(`renders/measure87.cpp`, run by `renders/make.py`; all it printed is in `renders/make.out`). Every measurement of
Steps 2 to 6 was made on lavapipe (llvmpipe, a GPU written in software), "the course's GPU" below, with
validation layer 1.4.357. The program's messenger returns `VK_FALSE`, so the layer reports and every call goes on:

@terminal renders/make.out 1-35

@figure strips

- **Primitives, not the draw's vertices.** A strip of 5 vertices wrote 9: its three triangles, each whole. A fan of 5
  the same; a line strip of 4, three lines, 6. A list of 7 wrote 6: the seventh makes no triangle. The specification
  (Vulkan-Docs 1.4.357, as every quote on this page): "Individual lines or triangles of a strip or fan primitive will
  be extracted and recorded separately", and "Incomplete primitives are not recorded."
- **The order.** Each triangle came out as Lesson 22's `PrimitiveVertices` lists it ([Lesson 22](lesson:22#step-9),
  Step 9): the strip's second triangle `1 3 2`. Another GPU may start a triangle at any of its corners, the winding
  kept, so a test of the order accepts a triangle turned round.
- **[[Instances]]** came one after another, each whole (`0/1` is vertex 0 of instance 1). Measured, not tested.

@details Deeper: the order, in the specification's words
"When the transformFeedbackPreservesProvokingVertex feature is not enabled, implementations may write out any vertex
within the primitive first, but all subsequent vertices for that primitive must be written out in a consistent
winding order" (Vulkan-Docs 1.4.357). That feature belongs to `VK_EXT_provoking_vertex`, which FRG does not enable.
@end

## Step 3 · Measured: a buffer too small, and the query {background}

Three triangles, 9 vertices, into a binding of 100 bytes: room for 6.25 vertices. Around the draw, two queries of the
type `VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT`. A query is a slot the GPU writes a count into, read back later
([Lesson 80](lesson:80#step-9), Step 9, made pools of timestamp queries; [Lesson 81](lesson:81#step-8), Step 8, pools
of occlusion and statistics queries). This type counts two things: the primitives written, and the primitives the
draws made. Each such query counts one **stream**: a numbered output a geometry shader may send vertices to (the
course's GPU has 4). A vertex shader writes stream 0 only. At the end, the capture's byte count went to a small
**counter buffer**:

@terminal renders/make.out 36-43

@figure fit

Two triangles were written, 96 bytes, and nothing of the third: not the 4 bytes that would have fitted. Nothing failed
and the layer said nothing. The only report is the query: 2 written, 3 needed. A capture that may run out of room must
compare them. Stream 1's query said 0 and 0: nothing went to it.

## Step 4 · Measured: a capture continued, and drawn again {background}

Two captures into one buffer, each in its own rendering. First 6 vertices, the end writing its byte count to the
counter. Then 3 more (vertices 6 to 8), begun from that counter, or without it:

@terminal renders/make.out 44-59

Begun from the counter, the second capture appended: 0 to 8, and the counter said 144. Begun without it, it wrote from
the start again: 6 7 8 in the places of 0 1 2. The specification asks for a barrier between an end that writes a
counter and a begin that reads it; here the capture without one appended the same, and the layer said nothing. As in
[Lesson 84](lesson:84#step-4), Step 4, that silence is no proof, and the barrier stays.

Then 9 vertices captured and drawn again as points by `vkCmdDrawIndirectByteCountEXT`, a draw whose vertex count the
GPU takes from the counter: (the counter minus `counterOffset`) divided by `vertexStride`, rounded down. A second
shader, `relay.vert`, captures what each drawn vertex read, plus 100:

@terminal renders/make.out 60-92

@figure resume

- 144 / 16 = 9 vertices; with a `counterOffset` of 16, 8: the offset shortens the count, it does not move the start;
  with a stride of 20, 7; with an offset of 144, 0.
- **An offset past the counter**, 160, drew 9 on the course's GPU, where the specification's formula,
  `vertexCount = floor(max(0, (counter - counterOffset)) / vertexStride)`, gives 0. FRG follows the formula.
- **Every offset not 0.** Bound from byte 16, the counter written at byte 4: the counter said 144, not 160. It counts
  from the binding's start, not the buffer's.

The barrier before the draw by byte count, four ways, synchronization validation on:

@terminal renders/make.out 93-110

All four drew the same 9 vertices and the layer said nothing, even with no barrier. Step 13 names both reads
of the counter all the same, because the specification says the draw reads it.

@details Deeper: the specification on the counter and its two reads
The barrier between an end and a resumed begin: "a [[pipeline barrier]] is required between the calls to
vkCmdEndTransformFeedbackEXT and vkCmdBeginTransformFeedbackEXT, with VK_PIPELINE_STAGE_TRANSFORM_FEEDBACK_BIT_EXT as
the source and destination stages, VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT as the source access and
VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT as the destination access". The counter's value is "the byte offset
from the start of the transform feedback buffer binding where the next vertex data would be written". For the draw,
`counter` stands for `*counterBufferPtr`, and "The effective firstVertex is zero". Among the accesses,
`VK_ACCESS_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT` is a counter "read when vkCmdBeginTransformFeedbackEXT executes";
`VK_ACCESS_INDIRECT_COMMAND_READ_BIT` is "indirect command data read as part of an indirect build, trace, drawing or
dispatching command", which the draw by byte count is. All from Vulkan-Docs 1.4.357. The last case of section 6
above was drawn from the counter at byte 4, with a `counterOffset` of 16 and the vertices bound from byte 32. It read
8 vertices, 1 to 8. The offset gave the 8, and the vertex buffer's binding the start at vertex 1.
@end

## Step 5 · Measured: the rasterizer on and off {background}

Two triangles covering a 32 x 32 target, captured once with a fragment shader that writes white, once with the
rasterizer discarding; each drawn in a rendering of one colour attachment, cleared to 0:

@terminal renders/make.out 111-122

The capture was the same both times; the pixels were 1,024 and 0. A capture does not need the rasterizer. A pipeline
that only captures needs no fragment shader and no attachment, and its rendering none: Step 2's captures had neither,
and the layer said nothing.

@details Deeper: the one report, VUID 06179
{os||Layer 1.4.370 reported nothing here, as the output above shows. What follows is the report layer 1.4.357 made. }For the pipeline that discards, layer 1.4.357 reported `VUID-vkCmdDraw-colorAttachmentCount-06179`. In its own words,
"Currently bound VkPipeline 0x880000000088 was created with VkPipelineRenderingCreateInfo::colorAttachmentCount (0)
which must be equal to VkRenderingInfo::colorAttachmentCount (1)" (`renders/words.out`; the handle's number may differ
from run to run). The program made that pipeline for one colour attachment, and the layer counted none. The
specification asks for a pipeline's fragment output state, where those colour formats belong, only when
`rasterizerDiscardEnable` is `VK_FALSE`; a pipeline made to discard has none, so it belongs in a rendering with none.
The program's messenger let the draw go on; under the tests' messenger the layer's report stops the call.
@end

## Step 6 · Measured: the rules {background}

Each rule broken once, recorded and never submitted, validation layer 1.4.357 watching. Each case ran in a child
process of its own, so a case the driver could not survive would end only itself; none crashed:

@terminal renders/make.out 123-164

- **The binding** (`vkCmdBindTransformFeedbackBuffersEXT`): the buffer's usage (02360); the offset a multiple of 4
  (02359) and below the buffer's size (02358). A size that runs past the buffer's end (02363, for 512 bytes in 256 and
  for 200 from offset 100). The binding below `maxTransformFeedbackBuffers` (02356, and 02357 for the first binding
  plus the count).
- **A counter buffer**: its own usage (02372), and room for its 4 bytes (02378).
- **The order**: begun once (02367), ended only while capturing (02375), nothing bound while capturing (02365), only
  inside a rendering (the two `renderpass` rules), and the rendering not ended while capturing (06781). The layer's
  message for that rule, though, does not name the capture: "vkCmdEndRendering(): in a render pass instance that was
  not begun in this command buffer.".
- **A pipeline that captures nothing**, begun while it was bound: 04128. **The draw by byte count**: a stride above
  `maxTransformFeedbackBufferDataStride` (02289), a counter offset not a multiple of 4 (04568).
- **No report**: a capture with no buffer bound, which the specification allows ("Any XfbBuffer emitted that does not
  output to an active transform feedback buffer will not be captured"). And a counter made without
  `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT`, read by a draw by byte count, though the 1.4.357 registry has that rule
  (`VUID-vkCmdDrawIndirectByteCountEXT-counterBuffer-02290`): the layer did not check it here, and the rule holds.

The line "vkCmdBeginTransformFeedbackEXT returned; next, vkCmdEndTransformFeedbackEXT" is the program's own: it
prints it between the two calls, so that a crash in either could be placed. The specification's words for each rule,
and the layer's, are in `renders/words.out`.

## Step 7 · What the framework decides {background}

| The decision | Why | Step |
|---|---|---|
| ask for the extension first, its features and limits only with it | only a GPU with the extension knows its structures ([Lesson 78](lesson:78#step-7), Step 7) | 9 |
| count captured primitives, each whole; how many fit | strips are taken apart; a primitive that does not fit is lost (Steps 2, 3) | 10 |
| the draw by byte count's count by the specification's formula | the course's GPU drew 9 where the formula gives 0 (Step 4) | 10 |
| the binding's rules checked, each with its VUID | the layer reports each (Step 6) | 11 |
| the commands loaded, one counter, for binding 0 | the counter says where binding 0 got to (Step 4) | 12 |
| one barrier after a capture, for every reader | the specification says who reads what; the layer is silent without one (Step 4) | 13 |

# Part 2 · Where the code goes

## Step 8 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Rasterizer/TransformFeedback.cpp` (new) | the support; the counting; the rules; the commands; the barrier | 9 to 13 |

The file starts as `frg/src/README.md` shows: the [[Rasterizer]] module's `Pch.hpp` first, then its own header,
`Rasterizer/TransformFeedback.hpp`, and `Devices/Device.hpp` for the `Device` that `Load` takes. Its functions go inside
the module's namespace, `FRG::Rasterizer`, with a `using namespace` line above it for each other module they use:
`FRG::Core` (for `Result` and `Error`) and `FRG::Devices` (for `Device`). Lesson 22's `PrimitiveCount`, which Step 10
uses, is in the same module.

`TransformFeedback.hpp` is given, with `TransformFeedbackSupport` and `TransformFeedback`. Run `TestEngine.bat 87` from
the `frg` folder before writing anything. All 10 tests wait, for fourteen functions:

@terminal sim/step-0.txt 4-27

# Part 3 · Build it

## Step 9 · What the device supports {quick sim=9} `TransformFeedbackSupport QueryTransformFeedback(VkPhysicalDevice physical);`

`QueryTransformFeedback` says what a GPU offers of transform feedback, as `QueryConditionalRendering` did for
conditional rendering ([Lesson 84](lesson:84#step-7), Step 7). This lesson's function says whether the GPU has the
extension and, only then, the extension's two features, three limits and two properties. `TransformFeedbackSupport`, given, holds them;
its defaults, false and 0, mean "none". It cannot fail.

Re-explained from Lessons 78 and 84: `vkEnumerateDeviceExtensionProperties`, called once for the count and once more
to fill a list that long, gives every extension the GPU has. An extension's features come in a structure put in the
`pNext` of a `VkPhysicalDeviceFeatures2`, which `vkGetPhysicalDeviceFeatures2` fills; its limits and properties the
same way, through a `VkPhysicalDeviceProperties2` and `vkGetPhysicalDeviceProperties2`. Each structure carries its own
`sType`. Only a GPU with the extension may be asked for its structures ([Lesson 78](lesson:78#step-7), Step 7). This
extension has two: `VkPhysicalDeviceTransformFeedbackFeaturesEXT` and `VkPhysicalDeviceTransformFeedbackPropertiesEXT`.

With `device` an FRG device on the course's GPU:

```
TransformFeedbackSupport s = QueryTransformFeedback(device.PhysicalHandle());
// s.extension, s.transformFeedback, s.geometryStreams, s.queries, s.draw: all true
// s.maxBuffers 4, s.maxBufferSize 4294967295, s.maxBufferDataStride 512
```

@linux
On Linux `s.maxBufferDataStride` is 2048: Mesa 26.3.3 reports a larger limit.
@end

**The contract.** `extension` is true when `VK_EXT_transform_feedback` is in the GPU's list; only then are the two
structures asked for, and each member copied from the field of its name, a `VkBool32` true when it is `VK_TRUE`.

The fields: `transformFeedback` and `geometryStreams` (streams other than 0) from the features;
`maxTransformFeedbackBuffers`, `maxTransformFeedbackBufferSize`, `maxTransformFeedbackBufferDataStride`,
`transformFeedbackQueries` and `transformFeedbackDraw` from the properties, into `maxBuffers`, `maxBufferSize`,
`maxBufferDataStride`, `queries` and `draw`. Without the extension the defaults stand, and the test expects exactly
that.

@byhand
Q: The stride read from `maxTransformFeedbackBufferSize`. What is `s.maxBufferDataStride`?
A: 4294967295, the size's limit cut to 32 bits, where the test expects {os|512|2048} ("9 support: stride from the buffer size" in `renders/mutations.out`).
Q: The features' structure without its `sType`. What do the two features read?
A: Both false, though the GPU has both; the limits are still right. The support's test fails on the comparison. The three tests that capture are skipped, "the GPU lacks transform feedback, its queries or its draw": 6 of 7 passing ("9 support: feature structure without its sType"). Layer 1.4.357 reported nothing in that run (`renders/keep/9_support_feature_structure_without_its_sType.txt`).

**Also required.** Checked only by reading, because the course's GPU has the extension, both features and both
properties. So every test passes without them (`renders/mutations.out`, "(passes)"): the structures asked for only
with the extension, `geometryStreams` read from its own field, and `draw` from its own. No validation error while the
test runs: it listens to the layer and fails on any.

**Write** `QueryTransformFeedback`, in the new `TransformFeedback.cpp`.

@details Need a reminder? std::strcmp
`std::strcmp(a, b)` (`<cstring>`) compares two C strings letter by letter and returns 0 when they are equal.
`VkExtensionProperties::extensionName` is such a string, in a `char` array.
@end

@mine

@seen One of the 10: the support's test.

## Step 10 · Counting what a capture writes {think sim=10} `uint32_t CapturedVerticesPerPrimitive(VkPrimitiveTopology topology) noexcept;   VkDeviceSize CapturedBytes(VkPrimitiveTopology topology, uint32_t vertexCount, uint32_t stride) noexcept;   uint32_t PrimitivesThatFit(VkPrimitiveTopology topology, VkDeviceSize room, uint32_t stride) noexcept;   uint32_t ByteCountVertices(uint32_t counterValue, uint32_t counterOffset, uint32_t vertexStride) noexcept;`

Four counts, no Vulkan call:

- how many vertices one captured primitive is written as
- how many bytes a capture of a draw writes
- how many whole primitives fit in a buffer
- how many vertices a draw by byte count draws.

They rest on Lesson 22's `PrimitiveCount(topology, vertexCount)` ([Lesson 22](lesson:22#step-8), Step 8): the
primitives a draw of that many vertices makes. A list rounds down (7 vertices, 2 triangles), a strip or a fan shares
vertices (5 vertices, 3 triangles), too few make none (a strip of 2). A capture writes each of those primitives whole
(Step 2): 1 vertex for a point, 2 for a line, 3 for a triangle. Lesson 22's `VerticesPerPrimitive` is not that number:
it gives 4 and 6 for the adjacency topologies, which FRG does not capture.

```
uint32_t per = CapturedVerticesPerPrimitive(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP);   // per: 3
VkDeviceSize bytes = CapturedBytes(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 5u, 16u);   // bytes: 144: 3 triangles x 3 x 16
uint32_t fit = PrimitivesThatFit(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 100u, 16u);    // fit: 2: 48 bytes a triangle
uint32_t drawn = ByteCountVertices(144u, 16u, 16u);                                  // drawn: 8: (144 - 16) / 16
```

**The contract.** Per primitive: 1, 2 or 3, and 0 for every other topology. Bytes: primitives x that x the stride, in
64 bits. Fit: the room over one primitive's bytes, rounded down. Drawn: `floor(max(0, counter - offset) / stride)`.

More cases, each a test's:

| The call | Result | Why |
|---|---|---|
| `CapturedBytes(TRIANGLE_LIST, 7u, 16u)` | 96 | 2 triangles: the seventh vertex makes none |
| `CapturedBytes(LINE_STRIP, 4u, 16u)` | 96 | 3 lines of 2 vertices |
| `CapturedBytes(TRIANGLE_STRIP, 2u, 16u)` | 0 | not one triangle yet |
| `CapturedBytes(POINT_LIST, 3u, 16u)` | 48 | 3 points of 1 vertex |
| `CapturedBytes(LINE_STRIP_WITH_ADJACENCY, 8u, 16u)` | 0 | an adjacency topology: not captured by FRG |
| `CapturedVerticesPerPrimitive` of `TRIANGLE_LIST_WITH_ADJACENCY` or `PATCH_LIST` | 0 | not captured by FRG |
| `PrimitivesThatFit(TRIANGLE_LIST, 47u, 16u)` | 0 | one triangle needs 48 |
| `PrimitivesThatFit(TRIANGLE_LIST, 96u, 16u)` | 2 | exactly two triangles' bytes |
| `PrimitivesThatFit(LINE_STRIP, 100u, 16u)` | 3 | 32 bytes a line: 3 lines take 96 of the 100 |
| `PrimitivesThatFit(TRIANGLE_LIST, 100u, 0u)`, or of `PATCH_LIST` | 0 | a primitive of 0 bytes fits nothing, and is never divided by |
| `ByteCountVertices(144u, 144u, 16u)`, `(144u, 160u, 16u)` | 0 | nothing left after the offset |
| `ByteCountVertices(144u, 0u, 0u)` | 0 | a stride of 0 is 0, not a division |

@byhand
Q: The whole product made in 32 bits and widened after. What is `CapturedBytes(POINT_LIST, 4294967295u, 512u)`?
A: 4294966784, where it should be 2199023255040: 4294967295 x 512 passes 2^32 and wraps first. The test of 64 bits fails ("10 bytes: in 32 bits").
Q: Only the first product in 32 bits: primitives x 3, then widened, then x 16. A strip of 4294967295 vertices?
A: 68719476592 instead of 206158430064: 4294967293 triangles x 3 already passes 2^32 and wraps to 4294967287 ("10 bytes: count x per primitive in 32 bits").
Q: `PrimitivesThatFit(POINT_LIST, 1ull << 40, 1u)`, with the quotient cut to 32 bits and not clamped?
A: 0, "nothing fits", where the answer is `0xFFFFFFFF`: 2^40 cut to its low 32 bits is 0 ("10 fit: no clamp, cut to 32 bits").
Q: `ByteCountVertices(144u, 160u, 16u)` without the comparison before the subtraction?
A: 268435455: 144 − 160 wraps to 4294967280, over 16. The test of the formula fails ("10 byte count: no max").
Q: `PrimitivesThatFit` without the guard for a primitive of 0 bytes, asked for a stride of 0?
A: A division by zero. TestEngine shows "A capture's bytes in 64 bits, and how many whole primitives fit" as `CRASHED`, with doctest's words for a division by zero, "Divide by zero error". The run stops there: "2 of 10 passing.   7 not run: the run stopped at the crash." (`renders/keep/10_fit_no_guard_for_a_primitive_of_0_bytes.txt`).

**Also required.** `noexcept` on all four, as in the header: MSVC 19.51 refuses a definition without it, "error C2382:
'PerPrimitive': redefinition; different exception specifications" (a small function of the same shape).

**Write** the four functions.

@details Need a reminder? Widening before multiplying
`uint32_t a = 4000000000u;` then `a * 2u` is made in 32 bits and wraps to 3705032704. `uint64_t(a) * 2u` converts first,
so the product is made in 64 bits: 8000000000. Converting the result, `uint64_t(a * 2u)`, is too late.
@end

@nudge
A strip of 5 makes how many triangles, and how many vertices does the capture write for them? Which of Lesson 22's
functions gave the first number?

@nudge
Which factor must become 64 bits so that no product before it is made in 32?

@nudge
In `ByteCountVertices`, what must you know about the two numbers before you subtract one from the other?

@mine

@seen Four of the 10: the counts' three tests pass too.

## Step 11 · The rules of a capture buffer {quick sim=11} `std::vector<std::string> ValidateCaptureBuffer(const TransformFeedbackSupport& support, uint32_t binding, VkBufferUsageFlags usage, VkDeviceSize bufferSize, VkDeviceSize offset, VkDeviceSize size);`

`ValidateCaptureBuffer` checks one capture binding before it is recorded: a buffer of `bufferSize` bytes made with
`usage`, bound at `binding`, from `offset`, `size` bytes (`VK_WHOLE_SIZE`, to the end), on a device with `support`'s
limits. It returns one string for each rule broken, each ending with its VUID in parentheses, as Lesson 84's
`ValidatePredicate` did ([Lesson 84](lesson:84#step-8), Step 8). Every rule is checked: one problem at a time would
hide the next.

With `s` Step 9's support of the course's GPU, and `kCapture` the usage
`VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT`:

```
std::vector<std::string> fine = ValidateCaptureBuffer(s, 0u, kCapture, 256u, 0u, VK_WHOLE_SIZE);
// fine: empty: binding 0 of 4, the usage, offset 0, the whole buffer
std::vector<std::string> bad = ValidateCaptureBuffer(s, 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 256u, 258u, VK_WHOLE_SIZE);
// bad: 4 problems, ending 02356 (binding 4 of 4), 02360 (a storage buffer), 02359 (258 is not
//      a multiple of 4) and 02358 (258 is past 256 bytes)
```

**The contract.** One problem for each of:

- the binding not below `maxBuffers`
- the usage without the bit
- the offset not a multiple of 4
- the offset not below `bufferSize`
- a size, not `VK_WHOLE_SIZE`, that runs past the end.

Each VUID is `VUID-vkCmdBindTransformFeedbackBuffersEXT-` followed by `firstBinding-02356`, `pBuffers-02360`,
`pOffsets-02359`, `pOffsets-02358`, and for the size two names:

| Binding (256 bytes) | Problems | Why |
|---|---|---|
| offset 0, size 512 | `pSizes-02362` only | a size larger than the whole buffer is FRG's 02362, and is not also 02363 |
| offset 100, size 200 | `pOffsets-02363` | 300 runs past 256 |
| offset 8, size `0xFFFFFFFFFFFFFFF8` | `pSizes-02362` only | larger than the buffer; offset plus size would wrap to 0 |
| offset `0xFFFFFFFFFFFFFFF8`, size 16 | 02358 and 02363 | past the end; offset plus size would wrap to 8 |
| binding 3, offset 252, size 4 | none | the last binding, the last 4 bytes |
| offset 100, size 156 | none | exactly to the end |

The 1.4.357 registry has no 02362: its 02363 covers every size that runs past the end, and layer 1.4.357 reported
02363 for the size of 512 (Step 6). FRG keeps 02362 for a size larger than the whole buffer, and the tests expect it.

@byhand
Q: The 02363 check made as `offset + size > bufferSize`. What does the fourth row give?
A: 02358 alone: `0xFFFFFFFFFFFFFFF8 + 16` wraps to 8, which is not past 256. The test of that binding fails ("11 rule: offset + size wraps"). Compare the size with `bufferSize - offset`, once the offset is known not to be past the end.
Q: `offset > bufferSize` in place of `offset >= bufferSize`. An offset of 256 in 256 bytes?
A: No problem, where 02358 is due: "less than the size", so an offset at the very end is already wrong ("11 rule: offset at the end allowed").
Q: A return after the first problem. How many problems in `bad`?
A: 1, the binding's, where the test expects 4 ("11 rule: stops at the first problem").

**Also required.** The words before each VUID say what is wrong, with its numbers. The tests look only for the VUIDs,
so a message without its numbers passes ("11 rule: no numbers in the text (passes)"). Checked only by reading.

**Write** `ValidateCaptureBuffer`.

@details Need a reminder? std::to_string
`std::to_string(258u)` is the `std::string` "258" (`<string>`). `"an offset of " + std::to_string(n)` joins a C string
and a `std::string` into a new `std::string`; `problems.push_back(text)` adds it to the end of the vector.
@end

@mine

@seen Six of the 10: the two tests of the rules pass too.

## Step 12 · The commands {quick sim=12} `static Core::Result<TransformFeedback> Load(const Devices::Device& device);   void Bind(VkCommandBuffer cmd, uint32_t binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size = VK_WHOLE_SIZE) const;   void Begin(VkCommandBuffer cmd, VkBuffer resumeFrom = VK_NULL_HANDLE, VkDeviceSize resumeOffset = 0u) const;   void End(VkCommandBuffer cmd, VkBuffer counter = VK_NULL_HANDLE, VkDeviceSize counterOffset = 0u) const;   void BeginQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream = 0u) const;   void EndQuery(VkCommandBuffer cmd, VkQueryPool pool, uint32_t query, uint32_t stream = 0u) const;   void DrawByteCount(VkCommandBuffer cmd, VkBuffer counter, VkDeviceSize counterOffset, uint32_t vertexStride, uint32_t bytesBefore = 0u) const;`

The Vulkan library does not export the extension's six commands: `vkGetDeviceProcAddr`, given the device's handle
and a command's name, returns a pointer to it, or null on a device made without the extension.
`ConditionalRendering::Load` found its two this way ([Lesson 84](lesson:84#step-9), Step 9). `Load` finds all six;
each member function records one, with the parts FRG always passes the same way filled in.

Vulkan's calls take arrays (of bindings, of counter buffers). FRG passes one, and keeps one counter, for binding 0.
That counter says where binding 0's capture got to, which is all a resume or a draw by byte count needs (Step 4).

With `device` made with the extension, `plain` without, `pool` a command pool, `queries` a pool of one stream query,
reset first, `out` 256 bytes and `counter` 16, each byte 0xFF. The capture runs inside a rendering with a pipeline of
`capture.vert` bound, and Step 13's barrier after it. `ImmediateSubmit(device, pool, record)`
([Lesson 15](lesson:15#step-16), Step 16) records one command buffer from `pool` by calling `record` with it, submits
it and waits for the GPU to finish it. Its `Result<void>` is success, or the error that stopped it:

```
Result<TransformFeedback> none = TransformFeedback::Load(plain);   // none: FeatureUnsupported
Result<TransformFeedback> x = TransformFeedback::Load(device);     // x: a value: the six commands
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    x->Bind(cb, 0u, out.Handle(), 0u, 100u);   // capture binding 0: bytes 0 to 99 of out
    x->Begin(cb);                              // a capture, from the binding's start
    x->BeginQuery(cb, queries, 0u);            // query 0 counts stream 0 from here
    vkCmdDraw(cb, 9u, 1u, 0u, 0u);             // 3 triangles drawn; room for 2
    x->EndQuery(cb, queries, 0u);              // query 0 stops counting
    x->End(cb, counter.Handle(), 0u);          // the capture's byte count, to byte 0 of counter
});   // ran: success. out: vertices 0 to 5; query 0: 2 written, 3 needed; counter: 96
```

**The contract.** `Load`: any of the six null is `FeatureUnsupported`. `Bind`: one buffer at `binding`, with its
offset and size. `Begin` and `End`: with a buffer, one counter for binding 0 at its offset; without, none.

Each records one Vulkan command: `Bind` `vkCmdBindTransformFeedbackBuffersEXT`, `Begin` and `End`
`vkCmdBeginTransformFeedbackEXT` and `vkCmdEndTransformFeedbackEXT`, `BeginQuery` and `EndQuery`
`vkCmdBeginQueryIndexedEXT` and `vkCmdEndQueryIndexedEXT`, `DrawByteCount` `vkCmdDrawIndirectByteCountEXT`. What FRG
passes for each argument, for when you are stuck, is in "Deeper: what FRG fills in" below.

The names cross in `DrawByteCount`: Vulkan's `counterOffset` is the bytes taken off the counter's value (Step 4), and
its `counterBufferOffset` where the counter sits in its buffer. Its parameters, in order: `instanceCount`,
`firstInstance`, `counterBuffer`, `counterBufferOffset`, `counterOffset`, `vertexStride`.

@byhand
Q: `Load` without its check for null. What does `none` hold?
A: A value, though that device has none of the six commands: the first one recorded with it would call through a null pointer. The test of a device without the extension fails ("12 load: no check").
Q: `Bind` passing `VK_WHOLE_SIZE` in place of `size`. What do `out` and query 0 hold?
A: Vertices 0 to 8, and 3 written, 3 needed: the binding is the whole 256 bytes, so the third triangle fits ("12 bind: size ignored").
Q: `Begin` with `resumeFrom` but ignoring it, always count 0. What does Step 4's resume write?
A: 6 7 8 3 4 5 and a counter of 48: the second capture starts at the binding's start again (Step 13's trace; "12 begin: never resumes").

**Also required.** The detail of `Load`'s error, "the device was made without VK_EXT_transform_feedback": the test
checks only the code. The counter's buffer is the caller's: it needs
`VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT` for the begin and the end (02372, and
`VUID-vkCmdEndTransformFeedbackEXT-pCounterBuffers-02380`), and `VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT` for a draw by
byte count (02290); the tests' counters have both.

**Write** `Load` and the six member functions.

@details Need a reminder? A function pointer from its name
`vkGetDeviceProcAddr(device, "vkCmdX")` returns a `PFN_vkVoidFunction`, a pointer of no particular type.
`reinterpret_cast<PFN_vkCmdX>(p)` gives it the command's own type, so it can be called with the command's parameters.
`Load` is a member, so it may fill the private members of a local `TransformFeedback`.
@end

@details Need a reminder? A lambda
`[&](VkCommandBuffer cb) { ... }` is a lambda: a function written where it is passed. `cb` is its parameter, given by
whoever calls it (here `ImmediateSubmit`, once); `[&]` lets its body use the variables around it (`x`, `out`,
`queries`, `counter`) by reference.
@end

@details Deeper: what FRG fills in
| Function | Vulkan command | What FRG fills in |
|---|---|---|
| `Bind` | `vkCmdBindTransformFeedbackBuffersEXT` | first binding `binding`, a count of 1, the addresses of `buffer`, `offset`, `size` |
| `Begin(cb, resumeFrom, resumeOffset)` | `vkCmdBeginTransformFeedbackEXT` | first counter 0; a count of 1 with `resumeFrom`, else 0 and two nulls |
| `End(cb, counter, counterOffset)` | `vkCmdEndTransformFeedbackEXT` | the same, with `counter` |
| `BeginQuery`, `EndQuery` | `vkCmdBeginQueryIndexedEXT`, `vkCmdEndQueryIndexedEXT` | the stream as the index; flags 0 (an occlusion query's `PRECISE` bit, not a stream) |
| `DrawByteCount` | `vkCmdDrawIndirectByteCountEXT` | 1 instance from instance 0; `counterOffset` as Vulkan's `counterBufferOffset`, `bytesBefore` as Vulkan's `counterOffset` |
@end

@mine

@seen Seven of the 10: the test of a device without the extension. The three that capture wait for Step 13's barrier.

## Step 13 · The barrier after a capture {think sim=13} `void RecordCaptureBarrier(VkCommandBuffer cmd);`

`RecordCaptureBarrier` records, outside any rendering, one barrier after a capture: what the capture wrote, made
visible to everything that may read it next.

Re-explained from [Lesson 84](lesson:84#step-10), Step 10: a `VkMemoryBarrier2` names a source (the stages and the
accesses before it, here writes) and a destination (the stages and accesses after it that must see them). It goes in
a `VkDependencyInfo`, recorded with `vkCmdPipelineBarrier2`. Each stage and each access is one bit of a mask.

A capture makes two writes, both at the stage `VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT`: the vertices, and at
its end, the counter. Five kinds of work may read them next:

| The reader | What it reads |
|---|---|
| a draw of the captured vertices | the vertices, as its vertex input |
| a draw by byte count | the counter, as the data of an indirect draw |
| a capture resumed from the counter | the counter, at its begin |
| another capture, writing after this one | nothing: it writes the same buffer and counter again, after these writes |
| the CPU, after the submit | the vertices and the counter, through mapped memory |

Here `Capture(cb, buffer, firstVertex, count, resume)` stands for Step 12's lines in a rendering of their own: `Bind`
of `buffer` at binding 0, `Begin` (from `counter` when `resume`), `vkCmdDraw` of `count` vertices from `firstVertex`,
`End` writing `counter`. `DrawAgain(cb, from, into)` draws `from` as a vertex buffer with
`x->DrawByteCount(cb, counter.Handle(), 0u, 16u)`, through `relay.vert`, capturing into `into`:

```
Result<void> ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
    Capture(cb, first, 0u, 6u, false);   // vertices 0 to 5 into first; counter: 96
    RecordCaptureBarrier(cb);            // the counter's write, before a resume reads it
    Capture(cb, first, 6u, 3u, true);    // from the counter: vertices 6 to 8 after them; counter: 144
    RecordCaptureBarrier(cb);            // first's vertices and the counter, before the draw reads them
    DrawAgain(cb, first, second);        // 144 / 16 = 9 points, each read from first, plus 100
    RecordCaptureBarrier(cb);            // second and the counter, before the CPU reads them
});   // ran: success. first: 0 to 8; counter: 144; second: 100 to 108
```

**The contract.** One `VkMemoryBarrier2`: from `TRANSFORM_FEEDBACK` with its two writes, to the stage and access of
each of the five readers (four stages, six accesses in all); in a `VkDependencyInfo`, recorded with
`vkCmdPipelineBarrier2`, outside any rendering.

@byhand
Q: `INDIRECT_COMMAND_READ` left out. What do the tests say on the course's GPU?
A: They pass ("13 barrier: no indirect read (passes)"): Step 4 measured the draw by byte count the same with no barrier at all, the layer silent. It is named because the specification says the draw reads the counter so: checked only by reading.
Q: Which of the table's rows does the specification ask for by name, between an end and a resumed begin?
A: The third: `TRANSFORM_FEEDBACK` to `TRANSFORM_FEEDBACK`, `TRANSFORM_FEEDBACK_COUNTER_WRITE` to `TRANSFORM_FEEDBACK_COUNTER_READ` (Step 4).
Q: Why "outside any rendering" in this course?
A: Inside a rendering begun with `vkCmdBeginRendering`, a barrier may name only framebuffer-space stages, the fragment shader, the fragment tests and the colour attachment output (`VUID-vkCmdPipelineBarrier2-srcStageMask-09556` in the 1.4.357 registry; the list is Vulkan-Docs 1.4.357's). The capture's stage, the indirect draw's and the host's are not among them, so the barrier goes after the rendering ends, as in the trace.

**Also required.** Every reader and the source are checked only by reading: with any one left out, or with no source,
every test passes here ("13 barrier: ..." lines marked "(passes)"). The three tests that capture need the
function only to exist, and run it after every capture.

**Write** `RecordCaptureBarrier`.

@details Need a reminder? Bits joined with |
`a | b` sets every bit set in `a` or in `b`: `VK_ACCESS_2_HOST_READ_BIT | VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT` names
both accesses in one mask.
@end

@details Deeper: the five readers' stages and accesses
| The reader | Stage | Access |
|---|---|---|
| a draw of the captured vertices | `VERTEX_ATTRIBUTE_INPUT` | `VERTEX_ATTRIBUTE_READ` |
| a draw by byte count, reading the counter | `DRAW_INDIRECT` | `INDIRECT_COMMAND_READ` |
| a capture resumed from the counter | `TRANSFORM_FEEDBACK` | `TRANSFORM_FEEDBACK_COUNTER_READ` |
| another capture, writing after this one | `TRANSFORM_FEEDBACK` | the two writes again |
| the CPU, after the submit | `HOST` | `HOST_READ` |

Each name starts `VK_PIPELINE_STAGE_2_` or `VK_ACCESS_2_`; the transform feedback ones end `_EXT`.
@end

@nudge
For each row of the table, which stage and which access does your destination need?

@nudge
What writes does the source name, and at which stage do they happen?

@mine

@seen All 10.

# Run the tests

## Step 14 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it.

```
cd frg
TestEngine.bat 87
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

**Done when** all 10 pass, and `TestEngine.bat 87 upto` passes too. Run with the lesson's answer, the first said:

@terminal sim/final.txt 4-7

and the second "901 of 901 passing", with 7 GPU tests of earlier lessons skipped on the course's GPU, each saying why.
Five of this lesson's tests need a GPU, and the last three one with transform feedback, its queries and its draw;
elsewhere they are skipped, and say so. "A buffer too small ..." also needs a second stream
(`maxTransformFeedbackStreams` of 2 or more: it queries stream 1, `VUID-vkCmdBeginQueryIndexedEXT-queryType-02339`),
and "A capture resumed ..." a second capture binding (it binds binding 1). The course's GPU has 4 of each, so neither
skip was seen here.

@details Deeper: how the tests themselves were tested
47 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 9 to 13,
were run through `TestEngine.bat 87` (`renders/mutations.py`, `renders/mutations.out`). 37 are caught: 36 by a failing
test, and one, Step 10's missing guard against a division by 0, by the crash that stopped the run. The ten marked
"(passes)" pass, each a rule the steps call checked only by reading:

- three of Step 9's (the structures asked for without the extension, `draw` read from the queries' field,
  `geometryStreams` from the other feature's)
- Step 11's message without its numbers
- six of Step 13's (the barrier with no source, or without its counter read, its indirect read, its vertex read, a
  second capture's writes or the host's read).

The kept runs' log lines name `Reference.cpp`, the file the reference engine's code was in; in your own run they name
your own files.
@end

@box At work
The extension says of itself: "The primary purpose of the functionality exposed by this extension is to support
translation [[layers]] from other 3D APIs", and "Unless this is needed for translation, it is recommended that developers
use alternative techniques of using the GPU to process and capture vertex data". A compute shader writes any buffer it
likes. So it is used in translation [[layers]], which carry OpenGL's transform feedback and Direct3D's stream output
over to Vulkan, and in the tests of drivers and of those [[layers]]. There a capture is the exact record of what the
vertex stage produced, to compare with a CPU's.
@end

# Where this shows up next

- [Lesson 88](lesson:88) is the GPU scene representation. Its warm-up is a fixit from this lesson: a colleague sizes
  capture buffers, and a strip of 5 vertices keeps only one of its triangles.
- [Lesson 89](lesson:89#step-7), Step 7, asks a GPU about mesh shaders in the shape of Step 9's `QueryTransformFeedback`:
  two structures, asked for only when the extension is there.
