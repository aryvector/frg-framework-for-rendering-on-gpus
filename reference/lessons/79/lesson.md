lesson: 79
title: External memory and semaphores
emoji: 🔗
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then five steps, each tested.
shape: 4

# Warm-up

One fixit from Lesson 78, about ten minutes. A colleague's table of material slots leaves two of them empty, and both
are reported, by your check and by the layer. Before you open a hint, say what the offset and the range of a buffer
[[descriptor]] with no buffer must be.

@fixit 78a

# Before you start

@outcome
One allocation of GPU memory with two owners: a device that exports it as {os|a Windows NT handle|a file [[descriptor]]}, and a second device that
imports the handle and reads and writes the same bytes. Measured first: what the GPU says it can share, memory crossing
between two devices, and what each rule of an import does when it is broken. Then `ExternalMemory.cpp`: what the
device shares, the rules of an import as a check, and exportable memory. Then the export and import through
{os|an NT handle, and the same pair for a file [[descriptor]], which this machine cannot run.|a file [[descriptor]]. The same pair for an NT handle is Windows' own, and your compiler never sees it.}

This lesson's outputs come from an AMD Radeon RX 9070 XT, not from lavapipe{os|: lavapipe has no external memory.|. Mesa's lavapipe shares memory on Linux too, so every test runs without a graphics card.}

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then five steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One allocation, two owners {background}

**What it is for.** So far every `VkDeviceMemory` belonged to one device. A video decoder in another program, a
Direct3D renderer, a second GPU: each has its own device. Copying every frame through the CPU costs time and memory.
Vulkan lets them share the bytes instead.

**Where it sits.** One device *exports* an allocation: it hands out a [[handle]]
for it, as Lesson 01's tickets are handles. A second device *imports* that handle as a `VkDeviceMemory` of its own.
Then there are two owners of one set of bytes.

On Windows the handle is an {{NT handle|nt handle|NT handles|A Windows kernel handle, the kind CreateEvent and CreateFile give: a number valid in one process, closed with CloseHandle.}}:
the same kind of number Windows gives for a file or an event, closed with `CloseHandle`. Vulkan calls this kind of
export `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT`, shortened here to `OPAQUE_WIN32`. "Opaque" means only
Vulkan, and APIs that work with it, can read what the handle names.

@linux On Linux the handle is a file descriptor
A small number, valid in one process, for something the kernel keeps open: a file, a socket, or here memory. It is
closed with `close`. Vulkan calls this export `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT`, shortened here to
`OPAQUE_FD`. Where this page says NT handle and `OPAQUE_WIN32`, you have a file [[descriptor]] and `OPAQUE_FD`. The
steps are the same. Where a rule or a result differs, a box like this one says so.
@end

@figure share

**One allocation, by numbers.** Device A allocates 1024 bytes and its GPU writes the values 1 to 256 into the 256
words. A exports the memory: it gets one NT handle. Device B imports that handle with the same size, and its GPU reads
word 0 as 1 and word 255 as 256. B's GPU writes 1000 into word 1; A's GPU then reads 1000 there. Step 3 is that run.

Two kinds of object take part: the memory, which holds the bytes, and a semaphore or a fence, which could order the
two devices' work on it. A program asks first, for each kind, whether this GPU can export and import it through this
kind of handle.

## Step 2 · Measured: what this GPU says it can share {background}

The GPU, asked through Vulkan 1.1's queries on a device made without any external extension. The program is
`renders/measure79.cpp`, run by `renders/make.py`; its lines are in `renders/make.out`, and each validation layer
message, whole, in `renders/words.out`. The program runs with validation layer 1.4.357 and listens to errors only.
Unlike the tests' messenger, its messenger lets a reported call go on, so what the GPU then does can be seen:

@terminal renders/make.out 1-31

Read it from the top:

@windows
- A storage buffer's memory can be exported and imported as `OPAQUE_WIN32`, and as `OPAQUE_WIN32_KMT`, a global
  share handle (the specification's words), met again in Step 4's table and Step 8's check. `OPAQUE_FD` (a file
  [[descriptor]], other systems' kind) and `DMA_BUF` (other systems' buffer sharing): nothing.
- Semaphores and fences cross too, through Windows' handles, and through no file [[descriptor]]. The device lists
  `VK_KHR_external_memory_win32`, the extension with the export and import commands, and no `_fd` extension.
- A plain storage buffer allows 4 of the 16 memory types, three of which the CPU can map. A buffer made for
  `OPAQUE_WIN32` allows one type, type 0, which the CPU cannot map. So the GPU reads and writes the shared bytes,
  with copies.
@end

@linux
- A storage buffer's memory can be exported and imported as `OPAQUE_FD`, and as `DMA_BUF`, the kernel's own way to
  share a buffer between programs and drivers. Windows' two kinds: nothing.
- Semaphores and fences cross too, as `OPAQUE_FD` or as `SYNC_FD`, a file [[descriptor]] of the kernel's own fence. A
  timeline semaphore crosses as `OPAQUE_FD` only. The device lists the three `_fd` extensions and no `_win32` one.
- A plain storage buffer allows 4 of the 7 memory types, and the CPU can map three of them. A buffer made for
  `OPAQUE_FD` allows the same four. Step 3 still takes type 0, which the CPU cannot map, and reads and writes the
  shared bytes with copies on the GPU.
@end

The two identifiers at the top are the GPU's, from `VkPhysicalDeviceIDProperties`, 16 bytes each: `deviceUUID` names
the device, and `driverUUID` the driver build in use. They come back in Step 4.

## Step 3 · Measured: exported and imported, between two devices {background}

Device A has a 1024-byte buffer made for {os|`OPAQUE_WIN32`|`OPAQUE_FD`}, and memory allocated for export with
`VkExportMemoryAllocateInfo` naming the same type. A's GPU writes 1 to 256 with `vkCmdUpdateBuffer`. Then
{os|`vkGetMemoryWin32HandleKHR`|`vkGetMemoryFdKHR`} gives the handle. Device B, on an instance of its own as another program would have, passes
the handle to `vkAllocateMemory` in a {os|`VkImportMemoryWin32HandleInfoKHR`|`VkImportMemoryFdInfoKHR`}:

@terminal renders/make.out 32-38

B read what A wrote, and A read B's 1000, so the two devices used one allocation. The handle was closed right after
the import, and the memory still worked. The layer reported no error.

Step 3 did two things to keep the reads defined; no run left either out. The buffer was handed between devices with a
queue family ownership transfer ([Lesson 59](lesson:59#step-3), Step 3): a release barrier on one side and an acquire
on the other. The other side's family is `VK_QUEUE_FAMILY_EXTERNAL`, new here. The specification (Vulkan-Docs
1.4.357) says it "represents any queue external to the resource's current Vulkan instance", as long as that queue
uses the same physical device and the same driver version, by `deviceUUID` and `driverUUID`. Device B is on an
instance of its own, so its queue is such a queue. And the CPU waited for each device's work to finish before the
other device started: that wait orders the two, so no semaphore was needed.

## Step 4 · Measured: imports that break a rule {background}

The same export each time, then an import that breaks a rule, or tests one:

@terminal renders/make.out 39-78

- **Half the size (case 3).** `vkAllocateMemory` succeeded, and the layer reported nothing about the import itself.
  Only the bind was reported: `VUID-vkBindBufferMemory-None-10741`, the buffer being larger than the memory. Nothing
  was read through it. The rule broken is VUID 01743: for `OPAQUE_WIN32` made by Vulkan, "the values of
  `allocationSize` and `memoryTypeIndex` must match those specified when the payload being imported was created". B's
  layer never saw A's export, so it could not check that.
- **Asking the handle its memory types (case 4).** `vkGetMemoryWin32HandlePropertiesKHR` is not for opaque handles:
  "handleType must not be one of the handle types defined as opaque" (VUID 00666). The driver answered anyway, with
  `memoryTypeBits` 0x1111, four types, though the export used type 0 only. So the memory type must come from the
  exporter.
- **A buffer not made for it (case 5).** The import succeeded and the bind was reported (VUID 02985): the importing
  buffer must name the handle type too.
- **The same handle twice (case 6).** Both imports succeeded, and the handle was still open afterwards. The
  specification (Vulkan-Docs 1.4.357): "Importing memory object payloads from Windows handles does not transfer
  ownership of the handle to the Vulkan implementation." The handle stays the caller's, to close with `CloseHandle`.
- **The exporter's memory freed first (case 7).** The import still worked and read the exporter's words: the open
  handle kept the bytes alive.
- **A handle that is no memory (cases 8 and 9).** An event's handle, then a closed one, each with the exporter's size
  and type, so every rule above is kept. `vkAllocateMemory` failed with `VK_ERROR_UNKNOWN`, the layer reported
  nothing, and the event's handle was still open, the caller's.
- **Memory allocated without `VkExportMemoryAllocateInfo` (case 10).** The layer reported VUID 00662, "handleType must
  have been included in VkExportMemoryAllocateInfo::handleTypes when memory was created", and the driver gave no
  handle. Memory is made exportable when it is allocated, not afterwards.

@linux What a file descriptor changes in these cases
- **Case 3.** The rule broken is VUID 01742, the same words as 01743, for `OPAQUE_FD`.
- **Case 4.** `vkGetMemoryFdPropertiesKHR` is not for opaque handles either (VUID 00674). This driver, RADV, refuses:
  `VK_ERROR_INVALID_EXTERNAL_HANDLE`, no memory types. The conclusion is the same: the type comes from the exporter.
- **Case 6.** Here the two systems differ. "The application must not perform any operations on the file [[descriptor]] after
  a successful import" (Vulkan-Docs 1.4.357): the import takes the [[descriptor]], and Vulkan closes it. The program
  passes a copy, made with `dup`, each time, so the first [[descriptor]] is still open for the second import.
- **Cases 8 and 9.** An eventfd's [[descriptor]], then a closed one: `VK_ERROR_INVALID_EXTERNAL_HANDLE`, where Windows'
  driver says `VK_ERROR_UNKNOWN`. A refused [[descriptor]] stays the caller's.
- **Case 10.** The same rule has another number, VUID 00671, and the driver gave no [[descriptor]].
@end

One rule no single device can check: the two identifiers, `deviceUUID` and `driverUUID`. The specification's
compatibility table (Vulkan-Docs 1.4.357, the page of `VkExternalMemoryHandleTypeFlagBits`) says, for `OPAQUE_WIN32`,
`OPAQUE_WIN32_KMT` and `OPAQUE_FD`: `driverUUID` "Must match", `deviceUUID` "Must match"; for `DMA_BUF`, "No
restriction". This machine has one GPU and one driver, so a mismatch was not measured.

@figure travels

## Step 5 · Semaphores, and five decisions {background}

A shared semaphore would let one device's queue wait for work the other device's queue signalled. This GPU can export
one through {os|an NT handle|a file [[descriptor]]} (Step 2), but this lesson's code only asks: `QueryExternalSemaphoreSupport` says, for a
handle type, what Step 2 printed. Without one, two devices order their work on the CPU, as Step 3 did: one waits
until the other's work is done, and only then submits its own.

So the framework decides five things:

- **Ask first.** For each kind of object and each handle type, as Step 2 did.
- **The export carries what the import needs.** Size, memory type and the identifiers go with the handle. Step 4 found
  the type is not to be asked of the handle, a wrong size goes unnoticed, and the identifiers are a rule only the two
  sides together can check.
- **Check before Vulkan.** Step 4's wrong size was accepted by `vkAllocateMemory`. The framework checks the rules
  first, and refuses with every problem named.
- **{os|The handle|An NT handle} stays the caller's** (Step 4, case 6). The caller closes it, after an import too.
- **A file [[descriptor]] too{os|, for other systems|}.** The engine keeps the same pair for `OPAQUE_FD`, whose import takes
  the [[descriptor]]: "The application must not perform any operations on the file [[descriptor]] after a successful
  import." (Vulkan-Docs 1.4.357) {os|This GPU has no `VK_KHR_external_memory_fd`, so here those two functions run only as far as their refusals.|This is the pair you run.}

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuMemory/ExternalMemory.cpp` (new) | what the device shares; the rules of an import; exportable memory; the export and the import, for a file [[descriptor]] and for an NT handle | 7 to 11 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `GpuMemory/ExternalMemory.hpp`,
and `Devices/Device.hpp` for the `Device` its functions take. Its functions go inside the module's namespace,
`FRG::GpuMemory`, with a `using namespace` line above it for `FRG::Core` (for `Result` and `Error`) and
`FRG::Devices` (for `Device`). Step 11 adds Windows' headers{os||, inside an `#ifdef _WIN32`}.

`ExternalMemory.hpp` is given, with `ExternalSupport`, `DeviceIds`, `ExportedMemory`, `MemoryImport` and
`ExportableMemory`. Run `TestEngine.bat 79` before writing anything. Fifteen tests wait{os|, and one is skipped on Windows for good: it imports a file [[descriptor]].|. A sixteenth, about an NT handle, is only in Windows' list.}

@terminal sim/step-0.txt 4-38

# Part 3 · Build it

## Step 7 · What the device shares {quick sim=7} `ExternalSupport QueryExternalBufferSupport(VkPhysicalDevice physical, VkBufferUsageFlags usage, VkExternalMemoryHandleTypeFlagBits handleType);   ExternalSupport QueryExternalSemaphoreSupport(VkPhysicalDevice physical, VkExternalSemaphoreHandleTypeFlagBits handleType);   DeviceIds QueryDeviceIds(VkPhysicalDevice physical);`

Step 2's three questions, as functions: can a buffer's memory be shared through this handle type, can a semaphore,
and what are the GPU's two identifiers. `device` below is a device made by `DeviceBuilder`; `PhysicalHandle()`
([Lesson 10](lesson:10#step-28), Step 28) gives the GPU it runs on.

A buffer's answer has a third part, `dedicatedOnly`. Some GPUs share a handle type's memory only as a *dedicated
allocation*: memory allocated for that one buffer alone, with a `VkMemoryDedicatedAllocateInfo` naming the buffer
(Step 9 makes one). `dedicatedOnly` true says the GPU requires that.

```
VkPhysicalDevice gpu = device.PhysicalHandle();                // the RX 9070 XT
ExternalSupport nt = QueryExternalBufferSupport(gpu, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                                VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    // nt: exportable true, importable true, dedicatedOnly false
ExternalSupport fd = QueryExternalBufferSupport(gpu, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                                VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);
    // fd: all three false
ExternalSupport sem = QueryExternalSemaphoreSupport(gpu, VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    // sem: exportable true, importable true, dedicatedOnly false
DeviceIds ids = QueryDeviceIds(gpu);
    // ids.device: byte 4 is 3, the other 15 are 0; ids.driver: the 11 letters "AMD-WIN-DRV", then 5 zeros
```

@linux
On Linux, with RADV, `nt` and `fd` change places: `fd` is exportable and importable, and `nt` is false three times. `sem`
is false twice, and asked about `OPAQUE_FD_BIT` it is true twice. `ids.driver` is the 12 letters "AMD-MESA-DRV", then 4
zeros.
@end

**The contract.** A buffer's answer is the `EXPORTABLE`, `IMPORTABLE` and `DEDICATED_ONLY` bits Vulkan gives for that
usage and handle type; a semaphore's, its two bits, with `dedicatedOnly` false. `QueryDeviceIds` copies all 16 bytes of
`deviceUUID` and of `driverUUID`.

Each question is one Vulkan 1.1 call: `vkGetPhysicalDeviceExternalBufferProperties`,
`vkGetPhysicalDeviceExternalSemaphoreProperties`, and `vkGetPhysicalDeviceProperties2` with a
`VkPhysicalDeviceIDProperties` in its `pNext` chain ([Lesson 06](lesson:6#step-5), Step 5). None can fail, so the
functions return plain values.

@byhand
Q: The same storage buffer, asked about `VK_EXTERNAL_MEMORY_HANDLE_TYPE_D3D12_RESOURCE_BIT` (a Direct3D 12 resource). What comes back?
A: {os|Importable and dedicated only, not exportable. Of the handle types this page asks about, it is the one with `dedicatedOnly` true. A version that never reads the bit says false here; the test asks only `OPAQUE_FD`, `DMA_BUF` and `OPAQUE_WIN32`, where this GPU never sets it, so that version passes every test (`renders/mutations.out`, "buffer: dedicated never (passes)").|All three false: Linux has no Direct3D 12. With AMD's driver on Windows it is importable and dedicated only, not exportable. None of the types the test asks about sets `dedicatedOnly` on this GPU, so a version that never reads that bit passes every test.}
Q: A version that reads the export bit for both `exportable` and `importable`. What does it say for `D3D12_RESOURCE`{os|| on Windows}?
A: Neither, where the truth is importable. The tests miss it on this GPU. For the three types they ask, the two bits are equal: {os|both set for `OPAQUE_WIN32`, both clear for the other two|both set for `OPAQUE_FD` and `DMA_BUF`, both clear for `OPAQUE_WIN32`} (`renders/mutations.out`, "buffer: export bit as import (passes)", MISSED). Only reading the right bit for each field is right.
Q: A `VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT` semaphore?
A: {os|Neither bit. A version that says every semaphore is exportable says true, and the test, which asks `OPAQUE_FD` and `SYNC_FD`, fails.|Both bits, as for `OPAQUE_FD`. The test asks about these two, so a version that says every semaphore is exportable passes it here, and fails it on Windows, where both answers are neither bit.}

**Also required.** Every structure has its own `sType`, the ones Vulkan only writes into too: an answer left without
one is a different structure to Vulkan. The layer (1.4.357) then reports
`VUID-VkExternalBufferProperties-sType-sType`, the tests' messenger stops the query, every answer comes back clear,
and the test fails. Three more tests are skipped: they ask this function whether the GPU can share, and hear no
(`renders/keep/buffer_sType_of_the_answer_left_out.txt`). The usage goes into the question: a usage of 0 breaks
`VUID-VkPhysicalDeviceExternalBufferInfo-None-09500`, and the same happens (`renders/keep/buffer_usage_not_asked.txt`).

**Write** the three functions, in the new `ExternalMemory.cpp`.

@details Need a reminder? Copying a C array into a std::array
`deviceUUID` is a plain array, `uint8_t[16]`, and `DeviceIds::device` is a `std::array<uint8_t, 16>`. One cannot be
assigned to the other with `=`. A loop over the 16 indices copies one element at a time.
@end

@mine

@seen

## Step 8 · The rules of an import {think sim=8} `std::vector<std::string> ValidateMemoryImport(const ExportedMemory& exported, const MemoryImport& import);`

`ValidateMemoryImport` lists every rule of Step 4 an import would break, before any Vulkan call. It compares two plain
structures. `ExportedMemory` is the handle and what travelled with it (the figure in Step 4). `MemoryImport` is what
the importer is about to allocate (size, memory type), its own identifiers, and the handle types of the buffer it will
bind. An empty list means no problem.

```
ExportedMemory e;                                  // fd -1, win32Handle null, OPAQUE_FD, size 0, type 0
e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
e.win32Handle = reinterpret_cast<void*>(0x40);     // a made-up handle: the check only asks whether there is one
e.allocationSize = 1024;
e.ids.device.fill(1);                              // the exporter's identifiers: all 1s, and all 2s
e.ids.driver.fill(2);
MemoryImport i;
i.allocationSize = 1024;                           // the exporter's size and memory type (0, in both)
i.ids = e.ids;                                     // the same device and driver
i.bufferHandleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
std::vector<std::string> none = ValidateMemoryImport(e, i);   // none: empty
i.allocationSize = 512;
i.ids.driver[0] = 9;
std::vector<std::string> two = ValidateMemoryImport(e, i);
// two[0]: "the driverUUIDs differ: an opaque handle crosses only to the same driver build"
// two[1]: "an allocation size of 512, not the exporter's 1024 (VUID-VkMemoryAllocateInfo-allocationSize-01743)"
```

**The contract.** Six questions, each adding its problem, in this order:

- Is there a handle.
- For the three opaque types only, the `deviceUUID`, the `driverUUID`, the size and the memory type against the
  exporter's.
- For every type, whether the buffer was made for the handle type.

The size and type problems end with VUID 01743 for the two Windows types and 01742 for `OPAQUE_FD`.

Where the handle is looked for depends on the type: `OPAQUE_WIN32` and `OPAQUE_WIN32_KMT` travel in `win32Handle`,
every other type in `fd`. Each row below is the matching import of the trace with one change:

| The change | The list |
|---|---|
| `win32Handle` null | `no handle: none was exported, or it was closed` |
| the export `OPAQUE_FD`, its `fd` still -1 | `no file descriptor: none was exported, or an import has taken it` |
| byte 15 of the importer's `deviceUUID` 9 | `the deviceUUIDs differ: an opaque handle crosses only to the same device` |
| memory type 2 | `memory type 2, not the exporter's 0 (VUID-VkMemoryAllocateInfo-allocationSize-01743)` |
| size 2048 | `an allocation size of 2048, not the exporter's 1024 (VUID-VkMemoryAllocateInfo-allocationSize-01743)` |
| the export `OPAQUE_FD` with `fd` 7, size 512 | `an allocation size of 512, not the exporter's 1024 (VUID-VkMemoryAllocateInfo-allocationSize-01742)` |
| `bufferHandleTypes` 0 | `the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)` |
| the export `DMA_BUF` with `fd` 7; the import other identifiers, size 4096, a `DMA_BUF` buffer | empty: no restriction |

@byhand
Q: A version that tests the size with `import.allocationSize < exported.allocationSize`. Which row of the table goes wrong?
A: Size 2048: its list comes back empty. "Must match" means equal, so a larger size is as wrong as half of it. The test tries 2048 and catches it.
Q: The export `OPAQUE_WIN32_KMT`, and byte 0 of the importer's `driverUUID` changed. What is the list, and what does a version that treats only `OPAQUE_WIN32` as Windows' give?
A: `the driverUUIDs differ: ...` alone. The other version looks in `fd` for the handle, finds -1, and gives `no file descriptor: ...` alone, missing the identifiers. The test catches it.
Q: The export has no handle, and the import gets everything else wrong too: other identifiers, size 0, memory type 1, no buffer handle types. How long is the list, and in what order?
A: Six: no handle, `deviceUUID`, `driverUUID`, size, memory type, buffer. A version that compares the driver first puts `driverUUID` second, and the test, which reads the problems by position, catches it.

**Also required.** Read only fields: no Vulkan call and no Windows call, so the function runs anywhere and cannot fail.
The made-up handle in the trace is never used.

**Write** `ValidateMemoryImport`.

@details Need a reminder? Comparing std::arrays
Two `std::array`s of the same type compare with `==` and `!=`, element by element: `a != b` is true when any element
differs. `std::to_string(1024)` gives the text `"1024"`.
@end

@nudge
Which type of export keeps its handle in `win32Handle`, and which in `fd`? Work that out once, at the top.

@nudge
Does the table hold `DMA_BUF` to the exporter's identifiers? Then which of the six questions does it get?

@mine

@seen

## Step 9 · Exportable memory, and the file descriptor's export {think sim=9} `Core::Result<ExportableMemory> AllocateExportable(const Devices::Device& device, VkBuffer buffer, VkMemoryPropertyFlags properties, bool dedicated, VkExternalMemoryHandleTypeFlagBits handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);   Core::Result<ExportedMemory> ExportMemoryFd(const Devices::Device& device, const ExportableMemory& memory);`

`AllocateExportable` makes memory that can later leave the device as `handleType`, for a given buffer. Step 4 found it
must be made so at allocation: a `VkExportMemoryAllocateInfo` naming the handle type goes in the allocation's `pNext`
chain. `ExportMemoryFd` is the export for `OPAQUE_FD`{os|, which this GPU cannot make|}. Below, `device` was made with
`VK_KHR_external_memory_win32`, and `from` is a 1024-byte storage buffer made for `OPAQUE_WIN32`
(`VkExternalMemoryBufferCreateInfo`), as the tests make theirs.

```
Result<ExportableMemory> m = AllocateExportable(device, from, 0, false, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    // m: memory, allocationSize 1024, memoryTypeIndex 0: the only type the buffer allows
Result<ExportableMemory> mapped = AllocateExportable(device, from, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, false,
                                                     VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    // mapped: FeatureUnsupported, "no memory type the buffer allows has the properties asked for"
Result<ExportedMemory> e = ExportMemoryFd(device, *m);
    // e: FeatureUnsupported, "the device was made without VK_KHR_external_memory_fd"
```

@linux The same trace on Linux
Read `OPAQUE_FD` for `OPAQUE_WIN32`, and `VK_KHR_external_memory_fd` for the extension. `m` is the same: 1024 bytes,
type 0. `mapped` succeeds, with type 2: the buffer allows types 0, 2, 3 and 5, and the CPU can map the last three. `e`
succeeds too: `fd` is 0 or more, with the size 1024, the type 0 and the device's identifiers. On a device made without
the extension it is the refusal shown above.
@end

**The contract.** `AllocateExportable` allocates the buffer's required size, of the first memory type its
requirements allow that has every property asked for, with a `VkExportMemoryAllocateInfo` naming `handleType`; it does
not bind. `ExportMemoryFd` looks up `vkGetMemoryFdKHR`, answers `FeatureUnsupported` when the device gives null, and
otherwise returns the [[descriptor]] with the size, the type and the device's identifiers.

The search for a type is the one `Device::FindMemoryType` makes ([Lesson 10](lesson:10#step-33), Step 33):
`vkGetBufferMemoryRequirements` gives the size and `memoryTypeBits`, one bit for each allowed type, and
`vkGetPhysicalDeviceMemoryProperties` lists the types. But `FindMemoryType` answers `NotSupported` when none fits, and
this function must answer `FeatureUnsupported`. `vkGetMemoryFdKHR` belongs to an extension, so it is asked for by name
with `vkGetDeviceProcAddr`, as `DeviceFunctions::Load` does ([Lesson 10](lesson:10#step-38), Step 38).

@byhand
Q: The buffer's requirements on this GPU: which types does it allow, and what flags has that type?
A: {os|`memoryTypeBits` 0x1 of 16 types: type 0 alone, whose only flag is `DEVICE_LOCAL`. That is why asking for `HOST_VISIBLE` fails above.|`memoryTypeBits` 0x2d of 7 types: types 0, 2, 3 and 5. Type 0's only flag is `DEVICE_LOCAL`, and type 2 is the first the CPU can map. That is why asking for `HOST_VISIBLE` gives type 2.}
Q: Asked for `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_PROTECTED_BIT`? And from a version that accepts a type with any one of the properties?
A: `FeatureUnsupported`: type 0 is not protected. The other version takes type 0, which has one of the two. The test asks for a protected type on top and catches it.
Q: Where does {os|`e`'s answer come from, on this device|the refusal come from, on a device made without the extension}?
A: `vkGetDeviceProcAddr` gave null for `vkGetMemoryFdKHR`{os|: this GPU has no `VK_KHR_external_memory_fd` (Step 2)|}. Calling through null would crash the program; the test of a device without the extension checks the answer.

**Also required.** With `dedicated` set, a `VkMemoryDedicatedAllocateInfo` naming the buffer goes in the chain behind
the export info: for a GPU that says `DEDICATED_ONLY`. No test here asks for one, so it is checked only by reading. A
failed `vkAllocateMemory` is `VulkanCallFailed` with its result (an `Error` keeps one: [Lesson 10](lesson:10#step-4),
Step 4), and so is a failed `vkGetMemoryFdKHR`; no test makes either fail, so those are checked only by reading too.
{os|The fd export's size, type and identifiers are never seen here: a successful fd export cannot run on this GPU.|The fd export's size, type and identifiers are what the next step's import is checked against.}

**Write** `AllocateExportable` and `ExportMemoryFd`.

@details Need a reminder? A function pointer from vkGetDeviceProcAddr
`vkGetDeviceProcAddr(device, "vkGetMemoryFdKHR")` returns a generic function pointer, or null if the device has no such
command. `reinterpret_cast<PFN_vkGetMemoryFdKHR>(...)` gives it its real type, after which it is called like a function.
@end

@nudge
"Every property asked for" is `(flags & properties) == properties`. What does `!= 0u` say instead?

@nudge
Which `ExportedMemory` fields does the importer need besides the [[descriptor]], and which function of Step 7 gives two of them?

@mine

@seen

## Step 10 · The file descriptor's import {quick sim=10} `Core::Result<VkDeviceMemory> ImportMemoryFd(const Devices::Device& device, ExportedMemory& exported, VkExternalMemoryHandleTypeFlags bufferHandleTypes);`

`ImportMemoryFd` turns an `OPAQUE_FD` export into memory of this device. It runs Step 8's check first, and the trace
stops there.

```
ExportedMemory e;                                  // handleType OPAQUE_FD, size 0, type 0
e.fd = 7;                                          // a made-up descriptor: the check runs before Vulkan sees it
e.ids = QueryDeviceIds(device.PhysicalHandle());   // this device's identifiers
Result<VkDeviceMemory> got = ImportMemoryFd(device, e, 0);
// got: InvalidArgument, "the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)"
// e.fd: still 7, the caller's
```

**The contract.** A `MemoryImport` of the exporter's size and type, this device's identifiers and `bufferHandleTypes`
goes to `ValidateMemoryImport`; any problem is `InvalidArgument`, the problems joined by `"; "`, and nothing is
imported. Otherwise `vkAllocateMemory` with a `VkImportMemoryFdInfoKHR`: on success `exported.fd` becomes -1, on
failure it is `VulkanCallFailed` and the [[descriptor]] stays the caller's.

@byhand
Q: The same, with byte 0 of `e.ids.driver` changed as well. What is the detail?
A: `the driverUUIDs differ: an opaque handle crosses only to the same driver build; the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)`: both, joined.

**Also required.** `exported.fd` becomes -1 only after a successful import: Vulkan owns the [[descriptor]] then.
{os|Neither that, nor the allocation, nor a failure of it can run on this GPU; the test that would make Vulkan refuse a [[descriptor]] is the one skipped on Windows. Checked only by reading.|Two tests run it: memory crosses between two devices, and Vulkan refuses a [[descriptor]] that is no memory, which stays the caller's.}

**Write** `ImportMemoryFd`.

@mine

@seen {os|The one test that imports a file [[descriptor]] is skipped on Windows, and this GPU has no `VK_KHR_external_memory_fd`.|All 15 pass: on Linux this is the last step with code to write.}

## Step 11 · Windows' NT handle: export and import {think sim=11} `Core::Result<ExportedMemory> ExportMemoryWin32(const Devices::Device& device, const ExportableMemory& memory);   Core::Result<VkDeviceMemory> ImportMemoryWin32(const Devices::Device& device, const ExportedMemory& exported, VkExternalMemoryHandleTypeFlags bufferHandleTypes);`

@linux Read this step, or skip it
It is Windows' version of Steps 9 and 10. The header and the tests are the same on both systems, but Linux has no
`windows.h`, so `TestEngine` asks for nothing here. My code stands between `#ifdef _WIN32` and `#endif`. If your
engine should build on Windows too, write it the same way.
@end

{os|The pair this GPU runs:|On Windows this is the pair that runs:} Step 3's export and import, through the engine. `a` and `b` are two devices made with
`VK_KHR_external_memory_win32`, each on an instance of its own, and `from` is Step 9's buffer, on `a`.

```
Result<ExportableMemory> m = AllocateExportable(a, from, 0, false, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
Result<ExportedMemory> e = ExportMemoryWin32(a, *m);
    // e: handleType OPAQUE_WIN32, win32Handle not null, fd -1, allocationSize 1024, memoryTypeIndex 0,
    //    ids those of a's GPU
Result<VkDeviceMemory> got = ImportMemoryWin32(b, *e, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT);
    // got: b's own VkDeviceMemory for the same 1024 bytes; e->win32Handle unchanged
CloseHandle(static_cast<HANDLE>(e->win32Handle));
    // the handle closed: the import holds its own reference to the memory
```

**The contract.** `ExportMemoryWin32` looks up `vkGetMemoryWin32HandleKHR` (null is `FeatureUnsupported`), asks it for
an `OPAQUE_WIN32` handle, and returns it in `win32Handle` with the size, the type and the device's identifiers.
`ImportMemoryWin32` makes Step 10's check the same way, then allocates the exporter's size and type with a
`VkImportMemoryWin32HandleInfoKHR`; the handle is never changed or closed by it.

The structures are `VkMemoryGetWin32HandleInfoKHR` for the export and `VkImportMemoryWin32HandleInfoKHR` for the
import. "For handle types defined as NT handles, the imported memory object holds a [[reference]] to its payload" (the
specification, Vulkan-Docs 1.4.357): that is why closing the handle at once is safe. The test across two devices does
exactly that, then has each GPU read what the other wrote, as Step 3 did.

The order of the import, with its two ways out:

@figure import_flow

@byhand
Q: The export's `driverUUID` changed, as if from another driver, and imported into a buffer of no handle types. What comes back, and what of the handle?
A: `InvalidArgument`, `the driverUUIDs differ: ...; the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)`. The handle is untouched and still open: the caller closes it. The test of an import the check refuses does this, and catches a version that gives the first problem only, or skips the check.
Q: `ExportMemoryWin32` on a device made without `VK_KHR_external_memory_win32`?
A: `FeatureUnsupported`, "the device was made without VK_KHR_external_memory_win32": `vkGetDeviceProcAddr` gave null. A test checks it.
Q: A version that leaves `handleType` at its default. What does the export say, and where does it fail?
A: `OPAQUE_FD`, with the handle in `win32Handle`. The test across two devices checks the type before it imports, and fails there.
Q: `vulkan_win32.h` included without `windows.h` before it. What does cl (MSVC 19.51) say?
A: `error C3646: 'hinstance': unknown override specifier`, and more: the header uses Windows' types without including the header that defines them.

**Also required.** At the top of the file, `windows.h` and then `vulkan/vulkan_win32.h`, which declares the Win32
commands and structures `vulkan.h` leaves out. Before them, `WIN32_LEAN_AND_MEAN` and `NOMINMAX`, each only if not yet
defined. `WIN32_LEAN_AND_MEAN` keeps `windows.h` from including headers this file never needs, `winsock.h`,
`shellapi.h` and `mmsystem.h` among them (the Windows SDK's `Windows.h`, read). `windows.h` defines `min` and `max` as
macros without `NOMINMAX`, and then `std::min(1, 2)` gives `error C2589: '(': illegal token on right side of '::'`; it
always makes `near` and `far` macros, so a variable named `near` gives `error C2513: 'int': no variable declared
before '='`. A build that already defines one of the two with other text, `#define WIN32_LEAN_AND_MEAN 1` say, would
otherwise get `warning C4005: 'WIN32_LEAN_AND_MEAN': macro redefinition`. A failed `vkGetMemoryWin32HandleKHR` or
`vkAllocateMemory` is `VulkanCallFailed`; no test makes either fail, so that is checked only by reading.

**Write** the includes, `ExportMemoryWin32` and `ImportMemoryWin32`.

@details Need a reminder? #ifndef around a #define
`#ifndef NAME` keeps the lines up to `#endif` only when `NAME` is not defined yet. Around `#define NAME`, it defines the
name once, whoever defined it first.
@end

@details Need a reminder? void* and static_cast
`ExportedMemory::win32Handle` is a `void*`, so the engine's header needs no Windows header. A `HANDLE` is itself a
`void*` underneath: it goes in as it is, and comes back out with `static_cast<HANDLE>(...)`.
@end

@nudge
Which three lines of Step 9's `ExportMemoryFd` change for the NT handle, and which stay the same?

@nudge
Does the import need to change anything in `exported`? The parameter is `const`: why is that allowed here, when Step
10's is not?

@mine

@seen

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson
TestEngine.bat 79
REM this lesson and every one before it
TestEngine.bat 79 upto
```

@tests
A buffer's sharing is what Vulkan reports for it | buffers
A semaphore's sharing is what Vulkan reports for it | semaphores
The identifiers are the device's deviceUUID and driverUUID | identifiers
An import that matches its export has no problem | none
A different device or driver is reported, for OPAQUE_FD | must match
A size or a memory type other than the exporter's is reported | 01742
A buffer not made for the handle type is reported | 02985
No file [[descriptor]] is reported | no fd
DMA_BUF is not held to the identifiers, the size or the type | DMA_BUF
An OPAQUE_WIN32 import is held to the same rules, and needs a handle, not a file [[descriptor]] | 01743
On a device made without VK_KHR_external_memory_win32, an NT handle is not exported | no NT handle
A device made without the extension cannot export | no extension
Memory exported by one device is read and written by another | across
An import the check refuses imports nothing, and the fd stays the caller's | refused
Exportable memory is of a type the buffer allows, with what was asked for | the type

{os|One more imports a file [[descriptor]], and is skipped on Windows:|On Linux the test about an NT handle that is not exported is not in the list, and this one is:}

| Test | What it proves |
|---|---|
| An import Vulkan refuses imports nothing, and the fd stays the caller's | a [[descriptor]] Vulkan refuses stays the caller's |

**Done when** 15 pass, {os|the file [[descriptor]] import's test is skipped, |}and `TestEngine.bat 79 upto` passes too.
Eight of the 15 need a GPU{os|, and so does the skipped one|}. The ones that share memory run through {os|an NT handle|a file [[descriptor]]}; on a GPU
that cannot share it they are skipped, with "the GPU cannot export and import this system's opaque memory handles"
beside them. Here they ran on the RX 9070 XT:

@terminal sim/final.txt 4-7

@details Deeper: which mistakes the tests catch here
51 wrong versions of the [[reference]] engine's code for this lesson, each one mistake against a rule of Steps 7 to
11, were run through `TestEngine.bat 79` on the RX 9070 XT (`renders/mutations.py`, `renders/mutations.out`). {os||On Windows, }33 fail
at least one of the 15 tests; two of those crash, calling an export command through the null pointer a device without
the extension gives. 18 pass all 15, each marked "(passes)". Eleven are in the file [[descriptor]]'s export and
import, which run here only as far as their refusals:

- the size, the type and the identifiers left out of the export
- a failed export not returned
- the check skipped or stopped at the first problem
- half the size given to Vulkan
- a refusal by Vulkan given the wrong code
- `exported.fd` set to -1 before the call, on a refusal, or never.

Two are Step 7's: `dedicatedOnly` never read, and the export bit read for `importable`. Two are
`AllocateExportable`'s: `dedicated` ignored, and a failed allocation not returned. Three are the NT handle's: a failed
export not returned, the memory type not carried (the only type the buffer allows is 0, the field's default), and a
refusal by Vulkan given the wrong code.

{os||On Linux, on the same GPU, 33 are caught, one of them by a crash, and 18 pass. The file [[descriptor]] is the handle
that works there: nine of the eleven above are caught, all but a failed export not returned and the type left out. Ten
of the 18 are mistakes in the NT handle's two functions, which Linux does not build. Another is every semaphore called
exportable, true of the types the test asks for here (Step 7). The other five are the two of Step 7 above, the two of
`AllocateExportable`, and `AllocateExportable` naming `OPAQUE_FD` whatever type it was asked for: the tests ask for
that type.}
@end

@box At work
This is how a frame can cross from one program to another without a copy: a decoder exports each frame's memory, and
the program that draws imports it. Which handle depends on who is on the other side. Between devices on the same GPU
with the same driver build, it is {os|`OPAQUE_WIN32`|`OPAQUE_FD`} (Step 4). From Direct3D 12, it is a Direct3D handle type such as
`D3D12_RESOURCE`{os|, which this GPU imports (Step 7's By hand)|}. {os||On Linux a video decoder or the desktop's compositor hands out a `DMA_BUF`, which this GPU imports (Step 2).} Where semaphores can be shared, as on this GPU (Step 2),
each frame's handover can be ordered on the GPU itself.
@end

# Where this shows up next

- [Lesson 80](lesson:80) is timestamp queries.
