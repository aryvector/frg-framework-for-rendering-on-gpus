lesson: 17
title: SPIR-V reflection
emoji: 🔬
kind: Engine
time: about three hours, in two sittings: the warm-up and Steps 1 to 10 (the format, then cutting it into instructions and reading strings), then Steps 11 to 16 (facts, sizes, descriptors, the reflection itself, the stage check). Step 10 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 15, about fifteen minutes. A colleague's bounds check accepts a write it should refuse: before you
run it, work out by hand what their check computes for an offset near the largest 64-bit number.

@fixit 15a

# Before you start

@outcome
A reader for SPIR-V, the compiled form of every shader. From a module's words it finds the shader's stage, and what it
reads from the stage before it and writes for the next. It finds which buffers and images it expects and where, and
how large its push-constant block is. Then a check that two stages agree, which names the location where they do not.
No GPU is needed: the tests run on SPIR-V words, or on facts written by hand.

**Time:** about three hours, in two sittings. First the warm-up and Steps 1 to 10 (the format, then cutting it into
instructions and reading strings). Then Steps 11 to 16 (facts, sizes, descriptors, the reflection itself, the stage
check). Step 10 is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · Two descriptions of the same bytes {background}

Lesson 04 met a push-constant block: a small block of numbers a program hands to a draw directly, without a buffer. The
shader declares it as `layout(push_constant) uniform PC { ... } pc;`, its members in order up to the last one it
reads. It needs that order because it finds each by the byte it starts at, not by its name
([Lesson 04, Step 1](lesson:4#step-1)). The program fills the same bytes from a C++ struct. So the block is described
twice, and nothing connects the two descriptions:

@figure drift

The same is true of everything a shader expects from outside: the values the stage before it writes, the buffers and
images it reads, and the numbers each is found by. Written twice, they drift apart the first time one side changes.

For the C++ struct against the GLSL block, nothing reports the drift. For the rest, the validation layer does, when it
is on: Khronos's checking layer between your program and the driver ([Lesson 10, Step 5](lesson:10#step-5)). It
reports each broken rule of the specification by its VUID, the rule's name ([Lesson 03, Step 6](lesson:3#step-6)). It
is off in a release build. It reports as a *pipeline* is made: the Vulkan object that holds a draw's shaders and
settings, which Lesson 02, Step 6 named (Lesson 21 builds one).

The compiled shader carries an exact description of all of it. Reading that description back out of the compiled code
is called {{reflection|reflection|reflection,reflects,reflected|Reading what a compiled shader expects from outside (its stage, inputs, outputs, resources, push block and workgroup size) back out of its SPIR-V, so the shader is the one place it is written down.}}.
With it, the shader is the one place these facts are written, and FRG asks it, with the layer off, and before any
pipeline exists.

## Step 2 · SPIR-V is a list of words {background}

Lesson 02 named
{{SPIR-V|spir-v|SPIR-V|The binary form a shader is compiled to for Vulkan: a header of five 32-bit words, then a list of instructions, each starting with its word count and its opcode.}}
as the binary form a shader is compiled to for Vulkan ([Lesson 02, Step 6](lesson:2#step-6)). It is not text. It is a
list of 32-bit words: a header of five, then instructions, one after another, to the end.

Here are the first 13 words of the compute shader the tests use (`spv17::kCompute`, in `frg/tests/Test17Modules.hpp`,
with the GLSL it was compiled from in a comment above it). A *compute shader* runs on its own, not as part of a draw,
over a grid of work items ([Lesson 55](lesson:55) builds its pipeline):

@terminal renders/make.out 1-14

The first five are the header. `spirv-dis`, the disassembler that comes with the Vulkan SDK, reads them like this:

@terminal renders/make.out 18-22

| Word | Value | What it is |
|---|---|---|
| 0 | `0x07230203` | the magic number: it marks the file as SPIR-V |
| 1 | `0x00010600` | the SPIR-V version, 1.6: the major number in bits 16 to 23, the minor in bits 8 to 15 |
| 2 | `0x0008000b` | the tool that made it: 8 in the high 16 bits is Khronos's Glslang Reference Front End (the SPIR-V registry's number), 11 in the low 16 is its own version |
| 3 | `0x0000002a` | the *bound*: 42. Every id in the module (the number an instruction gives what it makes: Step 5) is below it |
| 4 | `0x00000000` | always 0 |

Word 5 on are instructions:

@figure stream

## Step 3 · An instruction, word by word {background}

The first word of an instruction holds two numbers. The low 16 bits are its
{{opcode|opcode|opcode,opcodes|The number in the low 16 bits of a SPIR-V instruction's first word that says which instruction it is: 5 OpName, 15 OpEntryPoint, 71 OpDecorate, 59 OpVariable.}}:
which instruction it is. The high 16 bits are its word count, and the count includes that first word:

@figure word

So a reader can step from one instruction to the next without knowing what most of them mean. The compute module, from
word 5:

| At word | The word | Count | Opcode | The next instruction starts at |
|---|---|---|---|---|
| 5 | `0x00020011` | 2 | 17, OpCapability | 5 + 2 = 7 |
| 7 | `0x0006000b` | 6 | 11, OpExtInstImport | 7 + 6 = 13 |
| 13 | `0x0003000e` | 3 | 14, OpMemoryModel | 13 + 3 = 16 |
| 16 | `0x0009000f` | 9 | 15, OpEntryPoint | 16 + 9 = 25 |

The file may come from anywhere, damaged or made by hand, so two counts cannot be followed:

- **A count of 0.** Stepping forward by 0 never [[moves]] on: the walk loops for ever on a file someone handed you. A
  hang is far harder to find than an error message.
- **A count larger than the words left.** A file cut short can end in an instruction that claims more words than
  remain. Reading them reads past the end.

A count that fits can still be too small for its opcode: an OpName of one word has no id and no name. The walk does not
know what each opcode needs, so it keeps such an instruction. Whatever reads an instruction's operands later checks its
length first, and skips one that is too short (Step 11).

## Step 4 · The entry point: a string, then a stage {background}

Names are strings inside instructions: the entry point's name, `main`, and every variable's. SPIR-V packs a string four
bytes to a word, the first character in the lowest 8 bits, and ends it with a 0 byte:

@figure string

The string's length decides where the next operand starts: the word after the one that holds the 0 byte. The compute
module's OpEntryPoint, at word 16, shows it:

| Word of the instruction | The word | What it is |
|---|---|---|
| 0 | `0x0009000f` | count 9, opcode 15 |
| 1 | `0x00000005` | the stage, as an *execution model*: 5 is GLCompute |
| 2 | `0x00000004` | the id of the function `main` (Step 5) |
| 3 | `0x6e69616d` | `m`, `a`, `i`, `n`, lowest byte first |
| 4 | `0x00000000` | the 0 byte, and three more: `main` filled word 3, so its 0 needs a word of its own |
| 5 to 8 | `0x0000000b` ... `0x00000021` | the next operands start here, at word 5 |

A string with no 0 byte (a damaged file again) must stop at the end of its instruction, not read beyond it.

Word 1, the execution model, names the stage, one of FRG's `ShaderStage`s:

| Execution model | `ShaderStage` |
|---|---|
| 0 | `ShaderStage::Vertex` |
| 1 | `ShaderStage::TessControl` |
| 2 | `ShaderStage::TessEval` |
| 3 | `ShaderStage::Geometry` |
| 4 | `ShaderStage::Fragment` |
| 5 (GLCompute) | `ShaderStage::Compute` |
| 5313, 5314, 5315 | `ShaderStage::RayGeneration`, `ShaderStage::Intersection`, `ShaderStage::AnyHit` |
| 5316, 5317, 5318 | `ShaderStage::ClosestHit`, `ShaderStage::Miss`, `ShaderStage::Callable` |
| 5364 (TaskEXT), 5365 (MeshEXT) | `ShaderStage::Task`, `ShaderStage::Mesh` |

A model FRG has no stage for leaves the stage as it was.

## Step 5 · Everything is an id, and decorations come first {background}

Most instructions make something, a type, a constant, a variable, and give it a number, its
{{result id|result-id|result id,result ids,id,ids|The number a SPIR-V instruction gives what it makes (a type, a constant, a variable), written %N by the disassembler; every other instruction refers to it by that number.}},
written `%19` by the disassembler. Other instructions refer to it by that number. One storage buffer of the compute
shader (a buffer the shader may read and write; Step 13 has the kinds) is described by several instructions joined by
ids:

@figure ids

Some facts about an id are not part of what it is: its binding, its set, its location, whether it is a built-in. They
arrive as separate instructions, called
{{decorations|decoration|decoration,decorations,decorated|A SPIR-V instruction (OpDecorate, OpMemberDecorate) that attaches a fact to an id or to a member of a struct: its Location, Binding, DescriptorSet, Offset, BuiltIn.}}.
SPIR-V fixes the order of a module's sections, and the decorations come before the types and variables they are about.
Here they are in the compute shader, with the first types after them (`--raw-id` makes `spirv-dis` print ids as
numbers):

@terminal renders/make.out 41-58

So a decoration cannot be acted on when it is met: the id it is about has not been declared yet.

One more fact points forward. A compute shader runs its work in groups, *workgroups*, and declares the size of one:
the tests' `layout(local_size_x = 4) in;` is `OpExecutionMode %4 LocalSize 4 1 1` in its module
([Lesson 55, Step 2](lesson:55#step-2) has the full story). The size can come instead from *specialisation constants*,
constants a pipeline may replace when it is made. Then the module has OpExecutionModeId (331), mode LocalSizeId (38),
whose three operands are the ids of constants that come later in the module.

The reader therefore reads the whole module once, putting each instruction's facts in a table by id, and only then
answers questions, each a lookup:

@figure facts

## Step 6 · Sizes, and the push block {background}

A pipeline must be told how many bytes of push constants its shaders read (Lesson 21), so the reader works out the
block's size from its type. Types are built from smaller types:

- an int or a float has a width in bits;
- a vector is a component type and a count;
- a matrix is a column type and a column count (a `mat3` is three `vec3` columns);
- an array is an element type and a length;
- a struct is its members.

The compiler decorates each member of a block with its *Offset*, the byte it starts at, and the size is where the
furthest member ends:

@figure block

Two more decorations change the arithmetic. An array's *ArrayStride* is the distance between its elements, which in a
block is often more than an element's size: three `vec3`s 16 bytes apart take 48 bytes, not 36. A matrix member's
*MatrixStride* is the distance between its columns in the same way: a `mat3` with MatrixStride 16 takes 48 bytes.

## Step 7 · What each variable is: the storage class {background}

Every variable has a
{{storage class|storage-class|storage class,storage classes|Where a SPIR-V variable lives and who can see it: Input and Output (the stage interface), Uniform and StorageBuffer (buffers), UniformConstant (images and samplers), PushConstant, Function (locals).}}:
where it lives, and so which part of the shader's interface it is.

| Storage class | Number | What it is | In the compute shader |
|---|---|---|---|
| UniformConstant | 0 | images, samplers, acceleration structures (Step 13 has each kind) | |
| Input | 1 | what the stage before wrote; and built-ins the GPU fills in | `gl_GlobalInvocationID`, a built-in |
| Uniform | 2 | uniform buffers, and old-style storage buffers (Step 13) | |
| Output | 3 | what this stage writes for the next; and built-ins such as `gl_Position` | |
| Function | 7 | a function's local variables: not part of the interface | `i` |
| PushConstant | 9 | the push-constant block | `p` |
| StorageBuffer | 12 | storage buffers | `src`, `dst` |

Inputs and outputs are wired between stages by location: an output at location 0 feeds the next stage's input at
location 0, whatever their names ([Lesson 03, Step 3](lesson:3#step-3)). A built-in has no location.

The rest are resources, and each comes with four new words, one at a time.

A {{descriptor|descriptor|descriptor,descriptors|A small record that tells a shader where one resource is (a buffer, an image, a sampler), found by the shader at a set number and a binding number.}}
is a small record that tells the shader where one resource is: which buffer, which image.

The shader finds a descriptor by two numbers. The first is its **set**: a group of descriptors bound together.

The second is its **binding**: its place in the group. `layout(set = 0, binding = 1) buffer Out { ... } dst;` is found
at set 0, binding 1: the compute shader's decorations (Step 5) say `Binding 1` and `DescriptorSet 0` for `%19`.

A descriptor's **descriptor type**, a `VkDescriptorType`, says what kind of resource it points to: a uniform buffer, a
storage buffer, an image. A pipeline is made for a list of the descriptors it will read, each with its set, binding and
type, so reflection must give all three (Step 13 has the types). [Lesson 30](lesson:30) builds that list from what
reflection finds.

# Part 2 · Where the code goes

## Step 8 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Shaders/SpirvReflection.cpp` (new) | the whole reader, in the order the steps write it | 9 to 15 |

`frg/include/Shaders/SpirvReflection.hpp` declares all of it, and the small types it uses: `SpirvInstruction`,
`SpirvType`, `SpirvVariable` and `SpirvFacts`. They are in the [[Shaders]] module, so the file's definitions go inside
`namespace FRG::Shaders { ... }`, with a `using namespace FRG::Core;` line above it for `Result`, `Error` and `ErrorCode`
([Lesson 10](lesson:10)), which are Core's; `frg/src/README.md` shows the pattern.

Run `TestEngine.bat 17` before writing anything. All 37 tests wait, each for the first
function it needs (the first test is shown), and the functions to write come after the results:

@terminal sim/step-0.txt 4-7

@terminal sim/step-0.txt 81-95

`unsigned long long&` above is `ReadSpirvString`'s `size_t&`: with MSVC 19.51, a `size_t` is an `unsigned long long`.

# Part 3 · Build it

## Step 9 · Cutting a module into instructions {think sim=9} `Result<std::vector<SpirvInstruction>> SplitSpirv(std::span<const uint32_t> module);`

`SplitSpirv` is Step 3's walk: it checks the header, then cuts the words after it into instructions. Everything after
it works on instructions known to fit inside the module.

It returns a `Result` (Lesson 10): the value, or an `Error` saying why there is none. `HasValue()` asks which,
`Value()` gives the value, and `GetError().Code()` the error's code. A `Result` is made from an `Error` of a code and
a message, as in `Result<int> bad{Error{ErrorCode::OutOfMemory, "no memory left"}};`
([Lesson 10, Step 2](lesson:10#step-2)). That constructor is not `explicit`: a function whose result is a `Result` can
`return` an `Error`.

An instruction is a `SpirvInstruction`: its opcode, and `words`, a `std::span` over its words in the module (a [[view]] of
them, not a copy).

```
std::vector<uint32_t> module = {
    0x07230203u, 0x00010300u, 0u, 32u, 0u,   // words 0 to 4: a header (Step 2)
    0x00010000u,                             // word 5: count 1, opcode 0 (OpNop)
    0x00030005u, 7u, 0u,                     // words 6 to 8: count 3, opcode 5 (OpName)
    0x00020011u, 1u,                         // words 9 and 10: count 2, opcode 17 (OpCapability)
};
Result<std::vector<SpirvInstruction>> split = SplitSpirv(module);
                                             // split: a value, 3 instructions
const std::vector<SpirvInstruction>& in = split.Value();
                                             // in[0]: opcode 0,  words 5 to 5 of module
                                             // in[1]: opcode 5,  words 6 to 8
                                             // in[2]: opcode 17, words 9 and 10
uint32_t second = in[1].words[1];            // second: 7, module's word 7
```

`in[1].words` is not a copy: it is a [[view]] of `module`'s words 6 to 8, so `module` must outlive `split`.

**The contract.** Fewer than five words, a first word that is not `0x07230203`, a count of 0, or a count larger than
the words left: `ErrorCode::InvalidSpirv`. Otherwise every instruction, in order, its words from its first word on.

Further cases:

| The module | What `SplitSpirv` returns |
|---|---|
| no words at all | an error, `ErrorCode::InvalidSpirv` |
| two words, `0x07230203u` and `1u` | `InvalidSpirv`: no room for a header |
| the trace's, with word 0 `0xDEADBEEFu` | `InvalidSpirv`: not SPIR-V |
| the header alone, words 0 to 4 | a value: no instructions |
| the header, then `0x00000000u` | `InvalidSpirv`: a count of 0 |
| the header, then `0x00320005u` | `InvalidSpirv`: a count of 50, with 1 word left |
| `spv17::kCompute`, 306 words | a value: 77 instructions, whose counts add up to 301; the first is opcode 17 |

The messages are for a person: no test reads them. My two about a count end with the index of the word, `at word 5`,
so whoever opens the file in a hex viewer knows where to look.

@byhand
Q: A version whose walk starts at word 4. What does it return for the header alone?
A: `InvalidSpirv`. Word 4, the header's last, is 0, read as an instruction with a count of 0. The header alone must succeed.
Q: A version that, meeting a count of 0, stops and returns what it has. The header, then `0x00000000u`?
A: A value with no instructions: a damaged module passes for an empty one, and `ReflectSpirv` (Step 14) would describe a shader that needs nothing.
Q: A version that keeps each instruction's words from the word after its first, one fewer of them. What is `second` in the trace?
A: 0. `in[1].words` now starts at word 7, so its word 1 is module's word 8. Every later step counts an instruction's words from its first word, as the header's `SpirvInstruction` says.
Q: The last row of the table: why compare the count with the words left (the size less the position), and not the position plus the count with the size?
A: Lesson 15's habit ([Lesson 15, Step 2](lesson:15#step-2)): a sum can wrap round past the largest number and look small; a difference of two numbers already in order cannot. Here the position is below the size and a count is at most 65,535, so neither can wrap, and the habit is kept anyway.

**Also required.** `SpirvInstruction`'s `opcode` is a `uint16_t`. The low 16 bits you compute are a `uint32_t`, and
narrowing one inside braces is ill-formed. MSVC 19.51 refuses a `uint32_t` variable there (`error C2397: conversion
from 'uint32_t' to 'uint16_t' requires a narrowing conversion`), but lets `word & 0xFFFFu` written in the braces
through, without a warning, though the C++ standard forbids that too: the value is not a constant. So convert it with
`static_cast<uint16_t>`.

**Write** `SplitSpirv`, in the new file.

@details Need a reminder? std::span
A `std::span<const uint32_t>` is a [[view]] of a run of `uint32_t`s that someone else owns: a pointer and a count, nothing
copied. A `std::vector<uint32_t>` turns into one by itself. `s.size()` is the count, `s[i]` a word, and
`s.subspan(offset, count)` a [[view]] of part of it.
@end

@nudge
Two of the refusals need no walk. Which two, and what must the first of them protect the second from?

@nudge
The walk remembers one number from one instruction to the next. What is it, and where does it start?

@nudge
Which two counts must be refused before you follow them, and what is each compared with?

@mine

@seen

## Step 10 · Reading a string {quick sim=10} `std::string ReadSpirvString(std::span<const uint32_t> words, size_t& at);`

`ReadSpirvString` reads Step 4's packed string, and tells the caller where the next operand starts. It takes `at` by
reference (`size_t&`): the caller's own variable, which the function [[moves]] on.

```
std::vector<uint32_t> words = {0x6e69616du, 0x00000000u, 0x12345678u};
                                            // "main", its word of zeros, then one more word
size_t at = 0u;                             // at: the string starts at word 0
std::string name = ReadSpirvString(words, at);
                                            // name: "main"   at: 2, the word after the zeros
```

**The contract.** Returns the bytes before the first 0 byte, the lowest byte of each word first, and leaves `at` at
the word after the one holding the 0. With no 0 byte it stops at the end of `words`, and `at` is its size.

Further cases:

| `words` | `at` before | The string | `at` after |
|---|---|---|---|
| `{99u, 0x00006261u, 42u}` | 1 | `"ab"` | 2: the 0 is in word 1 itself |
| `{0x64636261u, 0x00000065u, 42u}` | 0 | `"abcde"` | 2 |
| `{0x64636261u}` | 0 | `"abcd"`: no 0 byte | 1, the size of `words` |

@byhand
Q: A version that takes the highest byte of each word first. What is `name` in the trace?
A: `"niam"`.
Q: A version that [[moves]] `at` past the 0's word only when the 0 is not the word's first byte. What is `at` after the trace?
A: 1: the word of zeros itself. The next operand would be read from the string's own terminator. (Lesson 19's warm-up, fixit 17a, is this bug in a colleague's code.)

**Write** `ReadSpirvString`.

@details Need a reminder? Shifts and masks
`0x6261u >> 8` is `0x62u`: each hex digit is 4 bits, so shifting right by 8 drops the two lowest digits.
`0x6261u & 0xFFu` is `0x61u`: `&` with `0xFF` keeps the lowest 8 bits and clears the rest.
@end

@nudge
How do you get byte 2 of a word, for any word?

@nudge
When the loop finds the 0 byte, which word is `at` still pointing at, and where must it point when you return?

@mine

@seen

## Step 11 · One pass, every fact by id {think sim=11} `SpirvFacts GatherSpirvFacts(std::span<const SpirvInstruction> instructions);`

`GatherSpirvFacts` is Step 5's single pass: it reads every instruction once and keeps what each says in a
`SpirvFacts` (the header), in tables by result id.

```
Result<std::vector<SpirvInstruction>> split = SplitSpirv(spv17::kCompute);
SpirvFacts facts = GatherSpirvFacts(split.Value());
                        // facts.stage: ShaderStage::Compute   facts.entryPointName: "main"
                        // facts.localSize: 4, 1, 1
                        // facts.names: 9 names     facts.variables: 5, in the module's order
```

**The contract.** Each instruction of the table below that has the words it needs, kept by id; the stage from the
execution model (Step 4); LocalSize's sizes, or LocalSizeId's constants, 1 for a missing one. Nothing fails.

What a module does not say stays at the value a new `SpirvFacts` starts with. The instructions it keeps, with:

- their operands by word number (word 0 is always the count and opcode);
- the fewest words each must have (Step 3);
- what the compute module has;
- what goes in the facts.


| The instruction, and its words | Fewest words | In the compute module (`spirv-dis`) | In the facts |
|---|---|---|---|
| OpName (5): 1 the id, 2 on the name | 3 | `OpName %19 "dst"` | `names[19]` is `"dst"` |
| OpEntryPoint (15): 1 the execution model, 2 the function's id, 3 on the name | 4 | `OpEntryPoint GLCompute %4 "main" ...` | `stage` from model 5; `entryPointName` |
| OpExecutionMode (16): 1 the entry point, 2 the mode, 3 to 5 its sizes | 6 | `OpExecutionMode %4 LocalSize 4 1 1` (LocalSize is mode 17) | `localSize` 4, 1, 1 |
| OpExecutionModeId (331): the same, mode LocalSizeId (38), 3 to 5 the constants' ids | 6 | | the constants' values, once the pass has read them |
| OpDecorate (71): 1 the id, 2 the decoration, 3 its value, if it has one | 3 | `OpDecorate %19 Binding 1` (Binding is 33) | `decorations[19][33]` is 1 |
| | | `OpDecorate %17 Block` (Block is 2, with no value) | `decorations[17][2]` is 1 |
| OpMemberDecorate (72): 1 the struct, 2 the member, 3 the decoration, 4 its value | 5 | `OpMemberDecorate %31 0 Offset 0` (Offset is 35) | `memberOffsets[31][0]` is 0 |
| OpConstant (43), OpSpecConstant (50): 1 the type, 2 the id, 3 the value | 4 | `%39 = OpConstant %6 4` | `constants[39]` is 4 |
| OpVariable (59): 1 its pointer type, 2 the id, 3 the storage class | 4 | `%19 = OpVariable %18 StorageBuffer` | a `SpirvVariable` of 18, 19 and 12 |
| a type, opcode 19 to 32, or 5341: 1 the id, then its operands | 2 | `%9 = OpTypeVector %6 3` (opcode 23) | `types[9]` is opcode 23, operands 6, 3 |

`spirv-dis` writes a result id before the `=`; in the words it is where the table says. An OpMemberDecorate
other than Offset and MatrixStride (7, which goes in `memberMatrixStrides` the same way) is not kept, and neither is
any other instruction.

Opcodes 19 (OpTypeVoid) to 32 (OpTypePointer) are every type a resource, an interface variable or a block is made of;
OpTypeFunction, 33, is a function's signature, never a variable's type. 5341, OpTypeAccelerationStructureKHR, is the
type of the scene a ray query reads ([Lesson 125](lesson:125)), and has no operands.

Further cases. The fragment and vertex modules give `ShaderStage::Fragment` and `ShaderStage::Vertex`. Only 4 and 5
are told apart by the tests: a new `SpirvFacts` already says `ShaderStage::Vertex`, so model 0, like the rest of Step
4's table, is checked only by reading it. An answer with no `case 0` passes all 37 tests, and the vertex module still
comes out Vertex. The gap shows only when another entry point came first: its stage is then kept (run in this lesson's
traces). RayGeneration and Miss swapped, or an unknown model taken as Vertex, pass every test too (measured). Step 5's
LocalSizeId, in a module of its own:

```
std::vector<uint32_t> module = {
    0x07230203u, 0x00010300u, 0u, 32u, 0u,   // a header
    0x0006014bu, 1u, 38u, 10u, 11u, 12u,     // count 6, OpExecutionModeId (331): LocalSizeId (38),
                                             //   from the constants %10, %11 and %12
    0x00040032u, 2u, 10u, 16u,               // count 4, OpSpecConstant (50): %10 is 16
    0x00040032u, 2u, 11u, 8u,                //                               %11 is 8
    0x00040032u, 2u, 12u, 4u,                //                               %12 is 4
};
Result<std::vector<SpirvInstruction>> parts = SplitSpirv(module);
SpirvFacts sized = GatherSpirvFacts(parts.Value());
                                             // sized.localSize: 16, 8, 4
```

With `%12` left out of the module, the size is 16, 8, 1: a workgroup 0 wide would run nothing.

The tests give these instructions too few words, in one module: OpName (1 word), OpEntryPoint (3), OpExecutionMode
LocalSize (5), OpExecutionModeId LocalSizeId (5), OpDecorate (2), OpMemberDecorate Offset (4), OpConstant (3),
OpVariable (2) and OpTypeFloat (1). Every one is skipped: the stage stays `ShaderStage::Vertex`, the entry point's name
empty, the local size 0, 0, 0, and every table empty. OpSpecConstant's length check and MatrixStride's are checked only
by reading them: the test's short constant is an OpConstant, and its short OpMemberDecorate an Offset.

@byhand
Q: A version that reads OpName's string from word 3. What does `facts.names[19]` hold?
A: The empty string. `OpName %19 "dst"` is three words, so `at` starts at the size of the words, and `ReadSpirvString` reads none. No name `dst` is found.
Q: OpName and OpEntryPoint pass `ReadSpirvString` a position. Why can that position not be the number `2` itself?
A: `at` is a `size_t&`: it must name a variable the function can change. MSVC 19.51 refuses a number there, with error C2664: `cannot convert argument 2 from 'int' to 'size_t &'`.
Q: `OpDecorate %17 Block` has no value, yet the table keeps 1. Why keep anything?
A: So that "does `%17` have Block?" can be answered: Step 13 asks it of BufferBlock, which has no value either. Keeping 0 would pass every test as well (measured), because later steps only ask whether the entry is there; 1 is what the header says.
Q: A version that looks the three constants up the moment it meets OpExecutionModeId. What is `sized.localSize`?
A: 1, 1, 1. No constant has been read yet when the mode is met, so all three are missing.

**Write** `GatherSpirvFacts`.

@details Need a reminder? std::map
`std::map<uint32_t, std::string> names;` keeps values by key. `names[19] = "dst";` adds the key 19, or replaces what it
held. `names.find(19)` gives the entry, or `names.end()` when there is none. A map of maps,
`decorations[19][33] = 1u;`, adds both keys as needed.
@end

@nudge
One `switch` on the opcode, one `case` for each row of the table. What does every case ask before it reads a word?

@nudge
OpExecutionModeId's constants come after it. What do you keep when you meet it, and when do you look them up?

@nudge
Fourteen execution models in the middle of the `switch` would hide its shape. Where else could they go, so that each `case` stays one instruction?

@mine

@seen

## Step 12 · The size of a type {think sim=12} `uint32_t SpirvSizeOf(const SpirvFacts& facts, uint32_t typeId, uint32_t matrixStride = 0u, uint32_t depth = 0u);`

`SpirvSizeOf` is Step 6's arithmetic: the size in bytes of a type as it is laid out in a block. Every type is asked for
the sizes of its parts, so the function calls itself. The tests write their facts by hand, a few types at a time:

```
SpirvFacts f;                              // f: no types yet
f.types[1] = SpirvType{22u, {32u}};        // %1: OpTypeFloat (22), 32 bits
f.types[2] = SpirvType{23u, {1u, 4u}};     // %2: OpTypeVector (23), four of %1: a vec4
f.types[3] = SpirvType{30u, {2u, 1u}};     // %3: OpTypeStruct (30) of %2, then %1
f.memberOffsets[3] = {{0u, 0u}, {1u, 16u}};
                                           // %3's member 0 at Offset 0, member 1 at Offset 16
uint32_t a = SpirvSizeOf(f, 1u);           // a: 4, 32 bits over 8
uint32_t b = SpirvSizeOf(f, 2u);           // b: 16, four floats
uint32_t c = SpirvSizeOf(f, 3u);           // c: 20, where member 1 ends: 16 + 4
```

That is the fragment shader's push block, `{ vec4 a; float b; }`, Step 6's figure.

**The contract.** Step 6's arithmetic, each part asked for its own size: a matrix's columns are `matrixStride` apart
when it is not 0, an array's elements their ArrayStride apart when it has one. A type it cannot size: 0.

Further cases, each new types added to the trace's `f`:

| The type | `SpirvSizeOf` |
|---|---|
| OpTypeInt (21), 64 bits (a `uint64_t`) | 8 |
| OpTypeMatrix (24) of four `vec4` columns (a `mat4`) | 64 |
| OpTypeMatrix of three `vec3` columns (a `mat3`) | 36; asked with `matrixStride` 16, 48 |
| OpTypeArray (28) of three `vec3`s: its length is `%7`, and `f.constants[7]` is 3 | 36; with `f.decorations[array][6]` (ArrayStride) 16, 48 |
| a struct `{ float at Offset 32; vec4 at Offset 0; }`, declared in that order | 36: the furthest end, not the last member's |
| a struct whose one member is a matrix of three `vec4` columns, MatrixStride 32 in `f.memberMatrixStrides` | 96: the member's stride, passed down |
| an id that is not in `f.types` | 0 |

An array's length is not a number but the id of a constant, so it is looked up in `constants`. An array whose length
constant is missing sizes 0: a wrong size must not look like a real one (no test has one; taking it as 1 passes every
test, measured).

### A type that contains itself

A damaged or hand-made module can make a vector whose component is itself: `f.types[5] = SpirvType{23u, {5u, 4u}};`.
Sizing it asks itself again and again, until the stack runs out and the program crashes. So `depth` counts how deep a
call is: 0 from outside, each part asked with `depth + 1`, and past 32 the answer is 0. A vector, a struct, an array
and a matrix of themselves each size 0.

The limit must stop no real type. The tests size a push block `{ float x; C c; }`, where `C` holds a struct that holds a
struct that holds a `vec4`. In glslang's layout, `c` is at Offset 16, so 32 bytes, its deepest float five levels
down.

@byhand
Q: A version whose depth limit is 2. What is that push block's size?
A: 16. `c` is sized 0, because the limit stopped a real type, so the furthest end is `c`'s Offset, 16.
Q: A version whose vector asks its component's size without passing `depth` on, so at 0 every time. The vector of itself?
A: It never stops: each call asks the same vector at depth 0 again, until the stack runs out. Measured: the test program crashed (`renders/mutations.out`, "the vector component asked at depth 0").
Q: A version that sizes a struct by its last member's end. The struct declared out of order?
A: 16: the `vec4` at Offset 0, declared last, ends at 16. The float at 32 is forgotten.
Q: A version that sizes a struct's members without their MatrixStride. The struct of the matrix member?
A: 48: three columns of 16 bytes, not of 32.

**Also required.** The default arguments, `= 0u`, are written in the header only (the rule of [Lesson 01, Step 4](lesson:1#step-4)):
written again on the definition, MSVC 19.51 refuses them (`error C2572: 'FRG::Shaders::SpirvSizeOf': redefinition of
default argument`).

**Write** `SpirvSizeOf`.

@details Need a reminder? Braces for a struct and a vector
`SpirvType{22u, {32u}}` fills a `SpirvType`'s members in order: `opcode` is 22, and `operands`, a
`std::vector<uint32_t>`, is the list `{32u}`. `f.memberOffsets[3] = {{0u, 0u}, {1u, 16u}};` gives the inner map two
entries, member 0 to 0 and member 1 to 16.
@end

@nudge
Every question of the facts is a lookup that may find nothing. How many different lookups does this step need, and would small [[helpers]] in an unnamed namespace make each "nothing" case appear once? Steps 13 and 14 will want them too.

@nudge
"Has a decoration" and "the decoration's value" sound like one question. Why are they two, when a value can be 0?

@nudge
Where in the function is the depth checked, so that no case can forget it?

@mine `HasDecoration` and `Decoration` are used from Step 13 on.

@seen

## Step 13 · The kind of descriptor {think sim=13} `VkDescriptorType SpirvDescriptorType(const SpirvFacts& facts, uint32_t storageClass, uint32_t typeId);`

`SpirvDescriptorType` says which descriptor type (Step 7) a resource needs: from its variable's storage class and, for
UniformConstant, from the type it holds. The kinds, from zero; each is taught fully later:

| `VK_DESCRIPTOR_TYPE_...` | What the shader reads through it | Declared in GLSL as | Full story |
|---|---|---|---|
| `UNIFORM_BUFFER` | a buffer of values it only reads | `uniform Params { vec4 k; } params;` | Lesson 30 |
| `STORAGE_BUFFER` | a buffer it may read and write | `buffer Out { vec4 v[]; } outb;` | Lesson 30 |
| `SAMPLER` | a sampler alone: how an image is read (filtering, edges) | `uniform sampler s;` | Lesson 26 |
| `SAMPLED_IMAGE` | an image, read with a sampler given apart | `uniform texture2D t;` | Lesson 30 |
| `COMBINED_IMAGE_SAMPLER` | an image and its sampler, together | `uniform sampler2D ts;` | Lesson 30 |
| `STORAGE_IMAGE` | an image read and written by texel, with `imageLoad` and `imageStore` | `layout(rgba8) uniform image2D img;` | Lesson 56 |
| `UNIFORM_TEXEL_BUFFER` | a buffer read as texels of one format | `uniform textureBuffer tb;` | Lesson 31 |
| `STORAGE_TEXEL_BUFFER` | a buffer read and written as texels of one format | `layout(rgba8) uniform imageBuffer ib;` | Lesson 31 |
| `INPUT_ATTACHMENT` | the pixel an earlier part of the pass wrote, at the same place | `layout(input_attachment_index = 0) uniform subpassInput sp;` | Lesson 67 |
| `ACCELERATION_STRUCTURE_KHR` | a scene arranged for tracing rays | `uniform accelerationStructureEXT as;`, with `#extension GL_EXT_ray_query : require` | Lesson 114 |

Each row was compiled alone in a fragment shader, with `layout(set = 0, binding = 0)` in front of it, by
glslangValidator (`-V --target-env vulkan1.3`), and reflected with this lesson's code: each gave the type in its row.
Without their `rgba8`, the two image rows do not compile, and neither does the subpass input without its
`input_attachment_index`.

In SPIR-V, an image is OpTypeImage (25). Its operands after its id are:

- the sampled type;
- *Dim* (1 is 2D, 5 Buffer, 6 SubpassData);
- Depth, Arrayed, MS;
- *Sampled* (1: read with a sampler; 2: read and written without one);
- the format.

OpTypeSampledImage (27) is an image with its sampler; OpTypeSampler is 26.

```
SpirvFacts f;                                               // f: no types yet
f.types[1] = SpirvType{22u, {32u}};                         // %1: a float
f.types[2] = SpirvType{25u, {1u, 1u, 0u, 0u, 0u, 1u, 0u}};  // %2: OpTypeImage of %1, Dim 2D, Sampled 1
f.types[3] = SpirvType{27u, {2u}};                          // %3: OpTypeSampledImage of %2
f.types[4] = SpirvType{30u, {}};                            // %4: a struct
VkDescriptorType t = SpirvDescriptorType(f, 0u, 3u);        // t: COMBINED_IMAGE_SAMPLER
VkDescriptorType u = SpirvDescriptorType(f, 0u, 2u);        // u: SAMPLED_IMAGE
VkDescriptorType v = SpirvDescriptorType(f, 12u, 4u);       // v: STORAGE_BUFFER: StorageBuffer decides
VkDescriptorType w = SpirvDescriptorType(f, 2u, 4u);        // w: UNIFORM_BUFFER
```

**The contract.** StorageBuffer (12): a storage buffer. Uniform (2): a storage buffer when the type is decorated
BufferBlock (3), else a uniform buffer. UniformConstant (0): by the type. Anything else: `VK_DESCRIPTOR_TYPE_MAX_ENUM`.

`VK_DESCRIPTOR_TYPE_MAX_ENUM` is a value no descriptor has, so a caller can test for "not a descriptor". BufferBlock is
how older SPIR-V wrote a storage buffer: a Uniform variable whose type carries that decoration.

Further cases, after the trace:

| The call | The answer |
|---|---|
| `f.decorations[4][3] = 1u;` (BufferBlock), then storage class 2, `%4` | `STORAGE_BUFFER` |
| storage class 1 (Input) or 9 (PushConstant), `%4` | `MAX_ENUM`: not a descriptor |
| 0, an image of Dim 2D, Sampled 2, format 4 (`rgba8`) | `STORAGE_IMAGE` |
| 0, an image of Dim Buffer (5), Sampled 1 | `UNIFORM_TEXEL_BUFFER`; with Sampled 2, `STORAGE_TEXEL_BUFFER` |
| 0, an image of Dim SubpassData (6) | `INPUT_ATTACHMENT` |
| 0, OpTypeSampler (26), no operands | `SAMPLER` |
| 0, OpTypeAccelerationStructureKHR (5341) | `ACCELERATION_STRUCTURE_KHR` |
| 0, `%1`, the float | `MAX_ENUM` |
| 0, an id not in `f.types` | `MAX_ENUM` |

@byhand
Q: A version that reads Sampled from operand 6, the format. The `rgba8` storage image?
A: `SAMPLED_IMAGE`. Its format, 4, is not 2. Operand 5 is Sampled, in the order the SPIR-V specification gives.
Q: A version with no "anything else" check, which reads the type for every storage class. Storage class 1 with `%4`?
A: Still `MAX_ENUM`, because a struct is no descriptor type anyway. So no test catches that version (measured): the check is checked only by reading it, and it says what is meant.
Q: An image with fewer than six operands. What must the answer be, and why?
A: `MAX_ENUM`: there is no Sampled operand to read, and reading it would read past the list. No test has one: checked only by reading it.

**Write** `SpirvDescriptorType`.

@nudge
Which question settles the most cases for the least work: the storage class, or the type?

@nudge
BufferBlock has no value. Which kind of lookup tells you a type carries it?

@nudge
A `case` that declares variables needs its body in braces. Which case declares two?

@mine

@seen

## Step 14 · The reflection {think sim=14} `Result<ReflectionResult> ReflectSpirv(std::span<const uint32_t> spirv);`

`ReflectSpirv` is the function the rest of FRG calls: Steps 9 to 13 in one, from a module's words to a
`ReflectionResult` (the header). It first cuts the module and gathers its facts. `FRG_TRY(declaration, expression)`
([Lesson 10, Step 6](lesson:10#step-6)) declares your variable with the expression's value when it succeeds,
and otherwise returns its error from the function at once. So a damaged module reaches the caller as its error, not as
an empty interface that looks like a shader with no inputs.

```
Result<ReflectionResult> r = ReflectSpirv(spv17::kCompute);
const ReflectionResult& compute = r.Value();
                  // compute.stage: ShaderStage::Compute   entryPointName: "main"   local size: 4, 1, 1
                  // compute.pushConstantSize: 4, the block P { uint add; }
                  // compute.bindings: [0] set 0, binding 0, count 1, STORAGE_BUFFER, "src"
                  //                   [1] set 0, binding 1, count 1, STORAGE_BUFFER, "dst"
                  // compute.inputs and compute.outputs: empty
```

**The contract.** A module `SplitSpirv` refuses: its error. Otherwise the facts' stage, entry point and local size,
then each variable by its storage class, as below, with the bindings sorted by set then binding, and the inputs and
outputs by location.

### Each variable, by its storage class

A variable's type is always a pointer, an OpTypePointer (32). Its operands are a storage class and the type it points
to (in Step 5's figure, `%18` points to `%17`). What the variable holds is that pointed-to type. Then its storage
class (Step 7) says what it is. The fragment shader of the tests declares nine variables, in this order:

| Variable | Storage class, and its type | It becomes | Why |
|---|---|---|---|
| `colour` | Output, `vec4`, Location 0 | an output: location 0, 4 wide | an Output with a Location and no BuiltIn (11); the width is the vector's component count |
| `tint` | Input, `vec4`, Location 1 | an input: location 1, 4 wide | the same, for an Input |
| `textures` | UniformConstant, `sampler2D[3]` | a binding: set 0, binding 0, count 3, `COMBINED_IMAGE_SAMPLER` | a resource, because it has a Binding (33). An array of resources is one binding: its length constant is the count, and `SpirvDescriptorType` (Step 13) is asked about its element |
| `uv` | Input, `vec2`, Location 0 | an input: location 0, 2 wide | the same, at location 0 |
| `params` | Uniform, a struct decorated Block | a binding: set 0, binding 1, count 1, `UNIFORM_BUFFER` | its set is its DescriptorSet (34) |
| `picture` | UniformConstant, `image2D` (`rgba8`) | a binding: set 1, binding 0, count 1, `STORAGE_IMAGE` | Sampled 2 (Step 13) |
| `pc` | PushConstant, `{ vec4 a; float b; }` | `pushConstantSize` 20 | `SpirvSizeOf` (Step 12) of the block |
| `all` | UniformConstant, `sampler2D[]` | a binding: set 2, binding 0, count 0, `COMBINED_IMAGE_SAMPLER` | an OpTypeRuntimeArray (29) has no length: 0 stands for unbounded ([Lessons 41](lesson:41) and [42](lesson:42)) |
| `fade` | Input, `float`, Location 2 | an input: location 2, 1 wide | a scalar is 1 wide |

A binding's name is its variable's OpName, empty without one. A variable of any other storage class (Function,
Private) is not part of the interface.

glslang put the variables in the order `main` first uses them: `tint` before `uv` here, `dst` (binding 1) before `src`
(binding 0) in the compute module. Sorted, the results are the same whatever the compiler did.

### Further cases

| The module | What `ReflectSpirv` gives |
|---|---|
| the vertex shader: `layout(location = 0) out vec2 uv;`, and it writes `gl_Position` and reads `gl_VertexIndex` | one output, location 0, 2 wide: the built-ins are not part of the interface |
| a hand-made one: a sampler with a Binding and no DescriptorSet | a binding in set 0 |
| a hand-made one: an array of samplers whose length constant is not in the module | a binding of count 1 |
| the header, then `0x00000001u`: an instruction of count 0 | an error, `ErrorCode::InvalidSpirv`, `SplitSpirv`'s |
| the header alone | a value: the stage `ShaderStage::Vertex`, the default, and nothing else |

In the vertex shader `gl_Position` is a member of a block, `gl_PerVertex`, whose variable has no Location.

@byhand
Q: A version that takes the pointer's operand 0 as the variable's type. What is the compute module's `pushConstantSize`?
A: 12. Operand 0 is the storage class, 9, read as the id `%9`, which happens to be the module's `uvec3`. Seven of the tests fail.
Q: A version that skips a BuiltIn and keeps anything else that is an Input or Output. How many outputs does the vertex shader have?
A: Two. `gl_PerVertex`'s variable has no BuiltIn decoration of its own (its members have), so it gets through, with no Location.
Q: A version that takes a Location of 0 as no Location. The fragment shader's inputs?
A: Two: `tint` and `fade`. `uv`, at location 0, is lost. That is why "has a decoration" and "its value" are two questions.
Q: A version that never sorts. What is the compute module's `bindings[0]`?
A: `dst`, binding 1: the order glslang declared them in.
Q: A stage has one push block. Why the largest, and not simply its size?
A: It says what is meant if a module ever had two. The last one's size passes every test too (measured), so this is checked only by reading it, and so are the names: no test reads one.

**Write** `ReflectSpirv`.

@details Need a reminder? Lambdas, std::sort and std::tie
`auto twice = [](int x) { return 2 * x; };` is a lambda: a small function written where it is needed; written with
`[&]` in place of `[]`, it can use the variables around it. `std::sort(v.begin(), v.end(), less)` sorts with
`less(a, b)`, true when `a` goes first. `std::tie(a.year, a.month) < std::tie(b.year, b.month)` compares by year, then
by month.
@end

@nudge
The loop is over the facts' variables. What is the first thing each one needs, before its storage class is any use?

@nudge
Which storage classes end the work for a variable at once, and with what?

@nudge
The decoration lookups you already have, and two small lambdas (find a type, find a name), keep the loop short. What does each give when there is nothing?

@mine

@seen

## Step 15 · Checking two stages agree {quick sim=15} `std::vector<std::string> ValidateStageInterface(const ReflectionResult& producer, const ReflectionResult& consumer);`

What one stage writes must be what the next reads. [Lesson 03, Step 6](lesson:3#step-6) met a mismatch: a `vec3`
input read where the plane's vertex shader wrote a `vec2`, which the validation layer named as
`VUID-RuntimeSpirv-OpEntryPoint-08743` while `shadertool` drew anyway. An input with no output at its location reads a
value nobody wrote, and a `vec3` written where a `vec4` is read leaves the fourth component undefined. Both shaders
compile; only the layer, when it is on, says so ("Deeper", below). `ValidateStageInterface` says so with the layer off:

@figure interface

The loop is over the consumer's inputs, because every input needs a producer. An output nobody reads is legal, if
wasteful, and reporting it would refuse working shaders.

Each `{location, width, name}` below fills a `ReflectedIoVariable` (the header), the type of `inputs` and `outputs`:

```
ReflectionResult vertex;
vertex.outputs = {{0u, 4u, "colour"}, {1u, 3u, "normal"}, {3u, 4u, "spare"}};
                       // vertex writes: location 0 a vec4, 1 a vec3, 3 a vec4
ReflectionResult fragment;
fragment.inputs = {{0u, 4u, "colour"}, {1u, 4u, "normal"}, {2u, 2u, "uv"}};
                       // fragment reads: location 0 a vec4, 1 a vec4, 2 a vec2
std::vector<std::string> problems = ValidateStageInterface(vertex, fragment);
                       // problems: 2 messages, in the order of the inputs
                       //   [0] holds "location 1": written 3 wide, read 4 wide
                       //   [1] holds "location 2": no output writes it
                       // location 3, written and never read: not reported
```

**The contract.** One message for each input of the consumer with no output at its location, or with an output of
another width, in the order of the inputs, each naming `location N`. None when they agree.

Further cases:

| The two stages | `problems` |
|---|---|
| a `vec4` written and read at location 0 | empty |
| a `vec4` written and a `vec2` read, at location 3 | one, naming location 3: the widths must be equal |
| no outputs, one input at location 7 | one, naming location 7 |

The widths must be equal, not "at least as wide". An output wider than its input is allowed only when the device
enables the `maintenance4` feature (core in Vulkan 1.3, but still a feature to enable). This check does not know which
device it is for, so it asks for the rule that holds on every one. The rest of each message is yours: the tests look
only for `location N`.

@byhand
Q: A version that loops over the producer's outputs and looks for an input at each. Which locations does it report in the trace?
A: 1 and 3, and not 2. Location 3, which is legal, is reported, and location 2, which is not, is missed.
Q: Why a list of strings, and not an `Error`?
A: A mismatch is not a failure of this function: the caller decides whether to refuse the pipeline or log a warning, and may want every problem at once, not the first.

**Write** `ValidateStageInterface`.

@details Need a reminder? std::find_if
`std::find_if(v.begin(), v.end(), test)` gives the first element for which `test(element)` is true, or `v.end()` when
there is none. `std::to_string(7u)` is `"7"`.
@end

@details Deeper: what the validation layer says, measured
The same kinds of case, as real vertex and fragment shaders (`renders/iface/` in the maintainer's measurements; their
locations differ from the figure's), one pipeline each, on this machine. The program's messenger returns `VK_FALSE`, so
every call goes on to the driver ([Lesson 10, Step 5](lesson:10#step-5)) and every pipeline is still created: the layer
reports, and does not refuse. Location 0 Component 3 is the fourth component of location 0, the one a `vec3` does not
write:

@terminal renders/make.out 103-129

With `maintenance4` enabled, the last case is silent:

@terminal renders/make.out 145-148

A pipeline [[layout]] that disagrees with a shader's resources is reported the same way, by its own VUID:

@terminal renders/make.out 130-144

Below, the same program's messenger now returns `VK_TRUE`, as the messenger the GPU tests add from Lesson 11 on does
(this lesson's tests use no GPU). For every case the layer reports, layer 1.4.357 stops the call itself, and no
pipeline is made. This run prints only each message's VUID:

@terminal renders/make.out 153-172
@end

@nudge
After the search there are three outcomes. Which two are problems, and what does each message need first?

@mine

@seen

# Run the tests

## Step 16 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 17
REM this lesson and every one before it
TestEngine.bat 17 upto
```

@tests
A module not starting with the SPIR-V magic number is rejected | word 0 checked
A module too short to hold a header is rejected | the size, before any word
A header with no instructions is a module of no instructions | the walk from word 5
An instruction claiming zero length is rejected rather than followed | a count of 0
An instruction running past the end of the module is rejected | the count against what is left
A well-formed stream is cut into its instructions | the count includes the first word; [[views]] into the module
A real module is cut into instructions that cover every word after the header | every count added up
A string is read four bytes to a word, the lowest byte first | byte 0 first
A string ends at its 0 byte, inside a word or in a word of its own | `at` past the 0's word
A string with no 0 byte stops at the end of the words | `at` is the size
The stage, the entry point and the local size come from their instructions | OpEntryPoint, LocalSize
Names, decorations and variables are kept by result id | the tables, by id
LocalSizeId takes its sizes from constants | looked up after the pass; 1 when missing
An instruction too short for its operands is skipped, not read past | every case's length
Types are kept by result id, the acceleration structure among them | 19 to 32, and 5341
Scalars, vectors and matrices have their sizes | width over 8, count, stride
A type that contains itself is refused, not followed for ever | `depth + 1`, 0 past 32
A type several levels deep is sized all the way down | the limit stops no real type
An array's size uses its ArrayStride | the length constant, the stride
A struct's size is the furthest end of any member | the largest Offset plus size
Buffers get their descriptor type from their storage class | 12, 2, BufferBlock
Images, samplers and the rest get theirs from their type | Dim and Sampled
A module SplitSpirv refuses is refused by ReflectSpirv, with its reason | `FRG_TRY`
A compute shader's storage buffers, push block and local size are read | StorageBuffer, the push size, LocalSize
Each resource gets its descriptor type, set and array count | DescriptorSet, the array's length
A runtime array of resources is one binding with a count of 0 | OpTypeRuntimeArray
A resource with no set, or an array with no length, still gets a set and a count | set 0, count 1
A push block's size runs to the end of its last member | `SpirvSizeOf` of the block
Inputs and outputs keep their locations and component counts | widths, sorted
Built-ins such as gl_Position are not reported as outputs | no Location: skipped
ReflectSpirv passes on the stage and the entry point | copied from the facts
Matching outputs and inputs agree | found, same width
An input with no matching output is reported | no producer
A component count mismatch is reported | widths compared
A problem report names the location it is about | `location N`
Every input is checked, and each problem names its location | every input; equal widths
An output nothing consumes is not an error | only inputs looked at

**Done when** all 37 pass, and `TestEngine.bat 17 upto` passes too.

@box At work
A reflection is only as trustworthy as the module it reads. Engines reflect the SPIR-V they actually load, never a
cached description written beside it, for the same reason this lesson exists: two descriptions drift. When a pipeline
fails to create with a [[layout]] error, or a shader reads zeros, first ask what reflection says the shader expects,
then what the C++ side provided. A mismatch between the two is usually the whole bug.
@end

# Going deeper

@details Why a hand-written reader and not a library
SPIRV-Reflect and SPIRV-Cross are the usual libraries, and an engine would use one. Writing the reader once is how the
format stops being opaque. After this lesson you can read `spirv-dis` output, and Lesson 20, which reads what the
driver made of a shader, starts from there. The reader is also a parser of input you did not write, and every
rule it follows (check the header, distrust the counts, never read past an end) applies to any binary format.
@end

@details Where this reader stops
The libraries handle much more of the format. This one [[handles]] what the course's shaders use, and its header lists
where it stops:

- row-major matrices (a member decorated RowMajor is sized as column-major, GLSL's default);
- pointers into buffers ([Lesson 75](lesson:75): 8 bytes in a block, 0 here);
- per-vertex arrays of geometry, tessellation and mesh stages;
- interface blocks, packed components, arrays of arrays;
- more than one entry point in a module (the last one's stage and name are kept, and every resource of the module is
  reflected, whichever entry point uses it).

Two entries with equal keys, the same set and binding or the same location, can come out in either order:
`std::sort` does not keep ties as they were; `std::stable_sort` would.
@end

@details Where BufferBlock went
The StorageBuffer storage class came with the [[extension]] SPV_KHR_storage_buffer_storage_class and became core in SPIR-V
1.3. Here glslang compiles one storage buffer (`renders/bufferblock.py`). For Vulkan 1.0 it writes BufferBlock and the
Uniform class, for Vulkan 1.3 Block and StorageBuffer:

@terminal renders/bufferblock.out 5-12

The 1.0 module's text, assembled as SPIR-V 1.4, is refused by the validator: BufferBlock is gone after 1.3.

@terminal renders/bufferblock.out 13-16
@end

@details What this lesson does not write
`SpirvReflection.hpp` also declares `ReflectSpecConstants`, which lists a module's specialisation constants by their
SpecId. It is a workshop item, tested by TestEngine's bonus tests; no lesson's tests need it.
@end

# Where this shows up next

- [Lesson 21](lesson:21) builds graphics pipelines, and takes their push-constant range and their vertex inputs'
  locations and widths from `ReflectSpirv` (from the widths it picks float formats).
- [Lesson 30](lesson:30) builds descriptor set layouts from the bindings reflection finds.
- [Lesson 55](lesson:55) builds compute pipelines, whose push-constant range comes from reflection too.
