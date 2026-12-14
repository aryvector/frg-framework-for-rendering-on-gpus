lesson: 79
title: External memory and semaphores
emoji: 🔗
kind: Engine
time: about two and a quarter hours: ten minutes of warm-up, thirty-five of reading with measurements, then five steps, each tested.

# Warm-up

One fixit from Lesson 78, about ten minutes. A colleague's table of material slots leaves two of them empty, and both
are reported, by your check and by the layer. Before you open a hint, say what the offset and the range of a buffer
[[descriptor]] with no buffer must be.

@fixit 78a

# Before you start

@outcome
One allocation of GPU memory with two owners: a device that exports it as a file [[descriptor]], and another device, in
this process or another, that imports it and reads and writes the same bytes. Measured first, on the course's GPU:
what it says it can share, memory crossing between two devices and between two processes, what each rule of an import
does when it is broken, and what it says of semaphores. Then `ExternalMemory.cpp`: what the device shares, the rules
of an import as a check, an export that carries what the importer needs, and an import that takes the [[descriptor]];
then the same on Windows, through an NT handle, which an import does not take.

**Time:** about two and a quarter hours: ten minutes of warm-up, thirty-five of reading with measurements, then five
steps, each tested.

@figure route

@labels

# Part 1 · The problem

## Step 1 · One allocation, two owners {background}

So far every `VkDeviceMemory` belonged to one device. A video decoder in another process, a second GPU, a compositor:
each has its own device, and copying every frame through the CPU costs time and memory. Vulkan lets one
device export an allocation as a handle, and another import that handle as its own `VkDeviceMemory`: the same bytes,
two owners. On Linux the handle is a POSIX file [[descriptor]], `VK_KHR_external_memory_fd`; its `OPAQUE_FD` kind, in the
specification's words, "specifies a POSIX file [[descriptor]] handle that has only limited valid usage outside of Vulkan
and other compatible APIs".

@figure share

Two kinds of object take part: the memory, which holds the bytes, and a semaphore or a fence, which could order the
work of the two devices on it. Each must be asked about first: whether this device can export it, and import it,
through this kind of handle.

## Step 2 · Measured: what the device says it can share {background}

The course's GPU, asked through Vulkan 1.1's queries, on a device made without any external extension (the
maintainer's measurement, `renders/measure79.cpp`, run by `renders/make.sh`; its own lines are in
`renders/make.out`, and the layer's reports, whole, in `renders/words.out`). The course's GPU is lavapipe (llvmpipe, a
software GPU; Vulkan 1.4.318). The program runs with the validation layer 1.4.357 and listens to errors only; unlike
the tests, whose messenger stops a call the layer reports, its messenger lets such a call go on, so that what the GPU
then does can be seen:

@terminal renders/make.out 1-18

A storage buffer's memory and an image's can be exported and imported as `OPAQUE_FD`. `DMA_BUF`, the Linux kernel's
buffer sharing, only imported; Windows' `OPAQUE_WIN32`, nothing. And no semaphore, binary or timeline, through
`OPAQUE_FD`, `SYNC_FD` or `OPAQUE_WIN32`, and no fence through any of the three: the device lists
`VK_KHR_external_semaphore` and `VK_KHR_external_fence`, which only ask, and neither `_fd` extension, which would
export and import. On this GPU nothing that orders GPU work can cross to another device through those [[handles]]; the
other handle types were not asked. The two identifiers matter in Step 4.

## Step 3 · Measured: exported, imported, in one process and two {background}

1024 bytes of host-visible memory, allocated with `VkExportMemoryAllocateInfo` for a buffer made with
`VkExternalMemoryBufferCreateInfo`, both naming `OPAQUE_FD`; the values 1 to 256 written into its 256 words;
`vkGetMemoryFdKHR`. Then a second device imports the [[descriptor]] with `VkImportMemoryFdInfoKHR` in `vkAllocateMemory`,
binds it to a buffer of its own, reads two words and writes 1000 into word 1. Every read and write here is the CPU's,
through `vkMapMemory`: no shader touches the memory. First in the same process, then in a child process with its own
instance and device:

@terminal renders/make.out 19-33

Both times the importer read what the exporter wrote, and the exporter read the importer's 1000: one allocation. The
layer (1.4.357) reported no error in either process. In the second, the exporter read word 1 after `waitpid` said the child had
ended: CPU reads and writes, ordered on the CPU, as any two processes order theirs. A semaphore orders queue work, not
the CPU's accesses, so it would not have been needed here; it is needed once the two sides' GPU queues read or write
the memory, which this measurement did not do. The child got the [[descriptor]] by `fork()`, which copies a process's
[[descriptors]]; an unrelated process receives it over a Unix socket, the `OPAQUE_FD` kind being, in the specification's
words, "transportable over a socket using an SCM_RIGHTS control message". That was not measured here.

## Step 4 · Measured: imports that break a rule {background}

The same export, then an import that breaks a rule, or tests one, each time:

@terminal renders/make.out 34-70

- **Half the size.** `vkAllocateMemory` succeeded, and the layer (1.4.357) reported nothing about the import itself;
  only the bind failed its check, the buffer being larger than the memory (`VUID-vkBindBufferMemory-None-10741`, a
  number of the 1.4.357 registry). The program let the bind go on, and word 255, past the 512 bytes, still read 256:
  a read past the memory that was mapped, which Vulkan leaves undefined. It came out right only because lavapipe
  happened to map the whole export; do not count on it.
  Under the tests the messenger stops the bind the layer reports instead (Step 10). The rule broken is VUID
  01742: for an `OPAQUE_FD` made by Vulkan, the allocation size and the memory type "must match those specified when
  the payload being imported was created". The importing device's layer, in its own instance, never saw the export.
- **Asking the [[descriptor]] its memory types.** `vkGetMemoryFdPropertiesKHR` is not for this kind: "handleType must not
  be VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT" (VUID 00674). The program let the call go on, and the course's GPU
  answered all the same, `VK_SUCCESS` and `memoryTypeBits` 0x1, against the rule, which says not to ask. So the memory type is not to be learnt from the
  [[descriptor]]: it must come from the exporter.
- **A buffer not made for it.** The import succeeded and the bind was reported (VUID 02985): the importing buffer
  must name the handle type too.
- **The same [[descriptor]] twice.** The second import failed with `VK_ERROR_INVALID_EXTERNAL_HANDLE`. A successful import
  "transfers ownership of the file [[descriptor]] from the application to the Vulkan implementation", and "The application
  must not perform any operations on the file [[descriptor]] after a successful import" (the page for
  `VkImportMemoryFdInfoKHR`).
- **The exporter's memory freed first.** The import still worked and read the exporter's words: the [[descriptor]] kept
  the memory.
- **A [[descriptor]] that is no memory.** A pipe's, then a number just closed, each with the exporter's size and type,
  so that every rule above is kept: `vkAllocateMemory` failed with `VK_ERROR_INVALID_EXTERNAL_HANDLE`, the layer
  reported no error, and the pipe's [[descriptor]] was still open afterwards, still the caller's. (The tests log
  every message the messenger receives, warnings too: there, the driver itself, lavapipe, sent one warning, whose text
  is only the result's name, `VK_ERROR_INVALID_EXTERNAL_HANDLE`. It comes with or without the layer
  (`renders/pipe/pipewarn.out`), and FRG's log files it under "Validation" all the same.)

And one rule no single process can check: the two identifiers. The specification's compatibility table for
`OPAQUE_FD`: `driverUUID` "Must match", `deviceUUID` "Must match"; for `DMA_BUF`, "No restriction" for both. (That
table is on the specification's page for `VkExternalMemoryHandleTypeFlagBits`, read on 8 November 2026 in the
Vulkan 1.3 registry.) The course has one GPU and one driver, so a mismatch was not measured.

@figure travels

## Step 5 · Semaphores, and what this GPU cannot show {background}

A semaphore exported the same way would let one device's queue wait for work another device's queue signalled: the
order two GPUs need once both use the memory on their queues, which Step 3's CPU reads and writes did not. The course's
GPU exports none (Step 2), so none of that was measured here, and this lesson's code only asks:
`QueryExternalSemaphoreSupport` says, for a handle type, what Step 2 printed for a binary semaphore. Without it, two processes order their
work on the CPU, as Step 3's did: one waits until the other says it is done, and only then submits its own.

So the framework decides five things:

- **Ask first.** Each kind of object, each handle type, as Step 2 did.
- **The export carries what the import needs.** Size, memory type and the identifiers go with the [[descriptor]]: Step 4
  found the type is not to be asked of it and a wrong size goes unnoticed, and the identifiers are the compatibility
  table's rule, which only the two sides together can check.
- **Check before Vulkan.** Step 4's wrong size was accepted by `vkAllocateMemory`: the framework checks the rules first,
  and refuses with every problem named.
- **The [[descriptor]] changes hands once.** After a successful import it is Vulkan's, and the framework marks it gone; after
  a refusal or a failed import it is still the caller's.
- **Each system its own handle.** Windows shares the same memory through an NT handle (`VK_KHR_external_memory_win32`,
  `OPAQUE_WIN32`), held to the same rules for the identifiers, the size and the type. Its ownership is the other way
  round: "Importing memory object payloads from Windows [[handles]] does not transfer ownership of the handle to the
  Vulkan implementation." The caller closes it with `CloseHandle`, after an import too.

# Part 2 · Where the code goes

## Step 6 · One file {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/GpuMemory/ExternalMemory.cpp` (new) | what the device shares; the rules of an import; export; import; the same through an NT handle | 7 to 11 |

The file starts as frg/src/README.md shows: the module's `Pch.hpp`, then its own header, `GpuMemory/ExternalMemory.hpp`,
and `Devices/Device.hpp` for the `Device` its functions take. Its functions go inside the module's namespace,
`FRG::GpuMemory`, with a `using namespace` line above it for each other module they use: `FRG::Core` (for `Result` and
`Error`) and `FRG::Devices` (for `Device`). Step 11 adds the Windows headers, for Windows only.

`ExternalMemory.hpp` is given, with `ExternalSupport`, `DeviceIds`, `ExportedMemory`, `MemoryImport` and
`ExportableMemory`. Run `TestEngine.bat 79` (Linux: `./TestEngine.sh 79`) before writing anything. All 16 tests wait:

@terminal sim/step-0.txt 3-38

# Part 3 · Build it

## Step 7 · What the device shares {quick} `ExternalSupport QueryExternalBufferSupport(VkPhysicalDevice physical, VkBufferUsageFlags usage, VkExternalMemoryHandleTypeFlagBits handleType);   ExternalSupport QueryExternalSemaphoreSupport(VkPhysicalDevice physical, VkExternalSemaphoreHandleTypeFlagBits handleType);   DeviceIds QueryDeviceIds(VkPhysicalDevice physical);`

@job
The three questions a program asks before it shares anything (Step 2). `QueryExternalBufferSupport`: can the memory of
a buffer made for `usage` be exported, and imported, through `handleType`, and must it then be a dedicated
allocation? `QueryExternalSemaphoreSupport`: can a semaphore be exported, and imported, through its `handleType`?
`QueryDeviceIds`: the device's `deviceUUID` and `driverUUID`, the two identifiers Step 4's compatibility table compares.
They go in the new `ExternalMemory.cpp`, in `frg/src/GpuMemory/`. None can fail: a device that shares nothing says so.

@idea
1. **Asked of the GPU itself, with no extension.** These are Vulkan 1.1's questions to a physical device, part of the
   core since 1.1: Step 2 asked them on a device made without any external extension, and the tests do the same, the
   validation layer watching. The caller passes the `VkPhysicalDevice`, as `Device::PhysicalHandle()`
   ([Lesson 10](lesson:10#step-28), Step 28) gives it.
2. **The buffer's question names its usage.** What a device can share of a buffer's memory may depend on what the
   buffer is for, so the question carries the usage beside the handle type, in a `VkPhysicalDeviceExternalBufferInfo`.
   The answer comes back in a `VkExternalBufferProperties` that the function makes and Vulkan fills.
3. **Every structure says what it is, the answer too.** Vulkan reads a structure's `sType` to know which structure it
   was handed, the ones it only writes into as well; one left at zero is a different structure to it.
4. **Bits into three answers.** Vulkan answers with a set of bits, `externalMemoryFeatures`. `ExternalSupport` holds
   three `bool`s, one for each bit that matters: exportable, importable, dedicated only. Each is "is that bit set".
5. **The semaphore: the same question, two bits.** Its own pair of structures and its own query. The "dedicated" bit
   is memory's alone (a semaphore has no allocation), so `dedicatedOnly` is always false.
6. **The identifiers ride in a chain.** `VkPhysicalDeviceIDProperties` is not asked for on its own: it goes in the
   `pNext` chain ([Lesson 06](lesson:6#step-5), Step 5) of a `VkPhysicalDeviceProperties2`, and one call fills both.
   Then each identifier's 16 bytes are copied into the framework's `DeviceIds`. A C array cannot be assigned to a
   `std::array`, so the copy goes element by element.
7. **Nothing to fail.** All three Vulkan queries return nothing: a device that shares nothing answers with its bits
   clear. So the functions return plain values, not a `Result`.

@plan
1. In `ExternalMemory.cpp`, `QueryExternalBufferSupport`: fill a `VkPhysicalDeviceExternalBufferInfo` with its
   `sType`, the usage and the handle type given, and make an empty `VkExternalBufferProperties` with its `sType`.
2. Call `vkGetPhysicalDeviceExternalBufferProperties` with the physical device and the two structures.
3. Read the answer's `externalMemoryFeatures` and return an `ExternalSupport`: exportable when
   `VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT` is set in it, importable when `VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT`
   is, dedicated only when `VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT` is.
4. `QueryExternalSemaphoreSupport`: the same with a `VkPhysicalDeviceExternalSemaphoreInfo` (its `sType` and the
   handle type), a `VkExternalSemaphoreProperties` and `vkGetPhysicalDeviceExternalSemaphoreProperties`. Return the
   exportable and importable bits of its `externalSemaphoreFeatures`, and dedicated only false.
5. `QueryDeviceIds`: make a `VkPhysicalDeviceIDProperties` with its `sType`, and a `VkPhysicalDeviceProperties2` with
   its `sType` whose `pNext` points to the first. Call `vkGetPhysicalDeviceProperties2`.
6. Copy each of the `VK_UUID_SIZE` bytes of `deviceUUID` into the result's `device` array, and each of `driverUUID`
   into its `driver` array. Return the result.

@rules
a buffer's answer is the `EXPORTABLE`, `IMPORTABLE` and `DEDICATED_ONLY` bits of the `externalMemoryFeatures` Vulkan gives for that usage and handle type | the header: the answer is what the physical device says of the memory of a buffer of that usage, shared through that handle type. The test asks Vulkan the same questions itself, for two usages and three handle types (`OPAQUE_FD`, `DMA_BUF`, `OPAQUE_WIN32`), and compares each of the three answers. The export bit read for the import one is caught (`renders/mutations.out`, "buffer: export bit as import").
the usage given is in the question | the specification: without a `VkBufferUsageFlags2CreateInfo` in the chain, `usage` must not be 0 (`VUID-VkPhysicalDeviceExternalBufferInfo-None-09500`); and what a device shares can depend on what the buffer is for. Asked without the usage, the layer (1.4.357) reports "pExternalBufferInfo->usage is zero" under that VUID and, under the tests, the tests' messenger stops the query: every answer comes back clear, so the test fails, and the four tests that share memory are skipped, the GPU now seeming unable to share (`renders/mutations.out`, "buffer: usage not asked"; that run's whole output is `renders/keep/buffer_usage_not_asked.txt`).
`dedicatedOnly` is read from its bit | the header's `ExternalSupport`: "memory only: an export or import must be a dedicated allocation" (Step 9 acts on it). The test compares it with Vulkan's bit, but the course's GPU never sets that bit, so never reading it passes every test here (`renders/mutations.out`, "buffer: dedicated never (passes)"): checked only on a GPU that says it.
a semaphore's answer is the `EXPORTABLE` and `IMPORTABLE` bits of its `externalSemaphoreFeatures`, with `dedicatedOnly` false | the header: "dedicatedOnly is always false". The test compares both bits for `OPAQUE_FD` and `SYNC_FD`, and expects `dedicatedOnly` false. A semaphore said always exportable is caught ("semaphore: always exportable").
`QueryDeviceIds` copies all 16 bytes of `deviceUUID` into `device`, and of `driverUUID` into `driver` | the header names each field's source, and for `OPAQUE_FD` both identifiers "Must match" (Step 4). The test compares each array with Vulkan's, byte for byte: the driver's identifier copied from the device's, and only half of each copied, are both caught ("[[ids]]: driver from device", "[[ids]]: half copied").
every structure has its own `sType`, the answer's too | the specification: each structure's `sType` must name it (`VUID-VkExternalBufferProperties-sType-sType` for the buffer's answer). An answer without its `sType` is caught: the layer (1.4.357) reports "pExternalBufferProperties->sType must be VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES" and, under the tests, the tests' messenger stops the query, so every answer comes back clear and the test fails ("buffer: sType of the answer left out"; the run's whole output is `renders/keep/buffer_sType_of_the_answer_left_out.txt`).

@checks

@hint
The buffer: a `VkPhysicalDeviceExternalBufferInfo` in, a `VkExternalBufferProperties` out,
`vkGetPhysicalDeviceExternalBufferProperties`. The semaphore: `VkPhysicalDeviceExternalSemaphoreInfo`,
`VkExternalSemaphoreProperties`, `vkGetPhysicalDeviceExternalSemaphoreProperties`. The identifiers: a
`VkPhysicalDeviceIDProperties` in the `pNext` of a `VkPhysicalDeviceProperties2`, `vkGetPhysicalDeviceProperties2`.
Every one of these structures, the ones Vulkan fills too, needs its `sType`. A bit is set when `(f & BIT) != 0u`.
A C array cannot be assigned to a `std::array`: copy it element by element.

@pseudo
QueryExternalBufferSupport(physical, usage, handleType):
    info = VkPhysicalDeviceExternalBufferInfo: sType, usage, handleType
    properties = VkExternalBufferProperties, sType set
    vkGetPhysicalDeviceExternalBufferProperties(physical, &info,
                                                &properties)
    f = properties.externalMemoryProperties.externalMemoryFeatures
    return { exportable    = the EXPORTABLE bit of f,
             importable    = the IMPORTABLE bit of f,
             dedicatedOnly = the DEDICATED_ONLY bit of f }

QueryExternalSemaphoreSupport(physical, handleType):
    info = VkPhysicalDeviceExternalSemaphoreInfo: sType, handleType
    properties = VkExternalSemaphoreProperties, sType set
    vkGetPhysicalDeviceExternalSemaphoreProperties(physical, &info,
                                                   &properties)
    f = properties.externalSemaphoreFeatures
    return { the EXPORTABLE bit, the IMPORTABLE bit, false }

QueryDeviceIds(physical):
    id = VkPhysicalDeviceIDProperties, sType set
    properties = VkPhysicalDeviceProperties2, sType, pNext = &id
    vkGetPhysicalDeviceProperties2(physical, &properties)
    for k from 0 to VK_UUID_SIZE - 1:
        ids.device[k] = id.deviceUUID[k]
        ids.driver[k] = id.driverUUID[k]
    return ids

@mine

@seen

## Step 8 · The rules of an import {think} `std::vector<std::string> ValidateMemoryImport(const ExportedMemory& exported, const MemoryImport& import);`

@job
`ValidateMemoryImport` compares an export (`ExportedMemory`: the handle, and what travelled with it) with an import
someone is about to make (`MemoryImport`: the size and memory type it will allocate with, the importing device's
identifiers, and the handle types of the buffer it will bind the memory to), and lists every rule of Steps 4 and 5 the
import would break. An empty list means none. It touches no Vulkan object and cannot fail; Steps 10 and 11 call it
before any import.

@idea
1. **Only fields are read.** Two plain structures are compared: no Vulkan object, no Windows call. So the function
   cannot fail, and it runs on every system, its Windows rules too. A Windows handle is only compared with null, never
   used: the test hands it a made-up one.
2. **The handle type decides which rules apply.** The specification's compatibility table (Step 4 quotes its
   `OPAQUE_FD` row) holds the opaque [[handles]], `OPAQUE_FD` and Windows' `OPAQUE_WIN32` and `OPAQUE_WIN32_KMT`, to the
   exporter's identifiers, and VUIDs 01742 (`OPAQUE_FD`) and 01743 (the two Windows types) hold them to its size and
   memory type. `DMA_BUF` has "No restriction": a dma-buf comes from other drivers too. So the first thing worked out
   is whether the type is one of the two Windows ones: that says where the handle travels, and which VUID to cite.
3. **Is there a handle at all?** An NT handle travels in `win32Handle`, and `fd` means nothing to it: a Windows export
   leaves `fd` at -1. Every other type travels in `fd`. None there means none was exported, or, for a file
   [[descriptor]], an import has taken it: Step 4 measured a second import of one failing.
4. **The opaque rules.** For the three opaque types: the two identifiers, then the size, then the memory type, each
   against the exporter's. Equal, not "no larger": the rule says "must match", and a size larger than the exporter's
   is as wrong as half of it.
5. **The buffer's rule, for every type.** The buffer the memory will be bound to must have been made for the handle
   type: its `bufferHandleTypes` must hold the exported type. Step 4 measured the bind of a buffer not made for it
   being reported.
6. **Every problem, in a fixed order.** Each question adds its problem and the next is still asked: a program learns
   all it must change in one go. The order is the order of the questions above.

Step 4's last figure is what each field of an `OPAQUE_FD` export is for; a Windows export carries its handle in
`win32Handle` instead (Step 11).

@plan
1. In `ExternalMemory.cpp`, `ValidateMemoryImport`: start an empty list of problems, and work out whether the
   exported handle type is `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT` or
   `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT` (the Windows types).
2. For a Windows type whose `win32Handle` is null, add `"no handle: none was exported, or it was closed"`. For any
   other type whose `fd` is below `0`, add `"no file descriptor: none was exported, or an import has taken it"`.
3. If the type is a Windows one or `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT`, take the VUID number `"01743"` for
   the Windows types and `"01742"` for the other, and make the checks of items 4 to 6, in that order.
4. If the import's device identifier differs from the exporter's, add
   `"the deviceUUIDs differ: an opaque handle crosses only to the same device"`; if the driver identifiers differ, add
   `"the driverUUIDs differ: an opaque handle crosses only to the same driver build"`.
5. If the import's allocation size is not the exporter's, add a problem made of `"an allocation size of "`, the
   import's size, `", not the exporter's "`, the exporter's size, `" (VUID-VkMemoryAllocateInfo-allocationSize-"`, the
   VUID number and `")"`.
6. If the import's memory type is not the exporter's, add one made of `"memory type "`, the import's type,
   `", not the exporter's "`, the exporter's type, and the same VUID ending as item 5.
7. For every type: if the import's `bufferHandleTypes` do not hold the exported type, add
   `"the buffer was not made for this handle type (VUID-vkBindBufferMemory-memory-02985)"`.
8. Return the list.

@rules
the missing handle, by type: for `OPAQUE_WIN32` and `OPAQUE_WIN32_KMT` a null `win32Handle` is the problem `no handle: none was exported, or it was closed`; for every other type an `fd` below 0 is `no file descriptor: none was exported, or an import has taken it` | the header: "for OPAQUE_WIN32 and OPAQUE_WIN32_KMT a null win32Handle, for every other type an fd below 0". The tests look for `no file descriptor` and `no handle`, and expect a Windows export with `fd` -1 and a handle to have no problem. Each half left out is caught, and so are the Windows types treated as any other (`renders/mutations.out`, "check: fd not checked", "check: win32 handle not checked", "check: win32 types as others").
for `OPAQUE_FD`, `OPAQUE_WIN32` and `OPAQUE_WIN32_KMT` only: a `device` array other than the exporter's is a problem naming `deviceUUID`, and a `driver` array, one naming `driverUUID` | the header, from the compatibility table: `OPAQUE_FD` and the two Windows types, each in a row of its own, "Must match" for both; `DMA_BUF` has "No restriction" (Step 4). The tests change one byte of each for `OPAQUE_FD`, and one byte of `deviceUUID` for `OPAQUE_WIN32`, and give `OPAQUE_WIN32_KMT` the same. Caught: either array not compared, `OPAQUE_WIN32_KMT` left out, and the opaque rules applied to `OPAQUE_FD` alone ("check: device not compared", "check: driver not compared", "check: KMT left out", "check: opaque rules not for Windows").
for the same three types: a size other than the exporter's is `an allocation size of N, not the exporter's M`, a memory type other than the exporter's `memory type N, not the exporter's M`, each ending `(VUID-VkMemoryAllocateInfo-allocationSize-01742)`, or `-01743` for the two Windows types | the header: 01742 for `OPAQUE_FD`, 01743 for the Windows two; VUID 01742 names both the size and the type. Not equal, not smaller: the rule says "must match", and the test tries 2048 for 1024. The tests read `512, not the exporter's 1024`, `memory type 0, not the exporter's 2`, `01742`, and for `OPAQUE_WIN32` `01743`. Caught: the size or the type not compared, a larger size allowed, and 01742 cited for the Windows types ("check: size not compared", "check: size larger allowed", "check: type not compared", "check: 01742 for the Windows types").
for every type: a buffer whose `bufferHandleTypes` lack the exported type is a problem ending `(VUID-vkBindBufferMemory-memory-02985)` | the header: "a buffer whose handle types lack the exported one". Step 4 measured the bind of a buffer not made for the handle being reported. The test tries no types, and `DMA_BUF`'s for an `OPAQUE_FD` export; the check left out is caught by three tests ("check: buffer types not checked").
`DMA_BUF` is held to the handle and the buffer's rules only | the header: `DMA_BUF` has "No restriction" on the identifiers, and is not held to the exporter's size and type. The test gives it other identifiers, a size of 4096 and memory type 0, and expects nothing; the opaque rules applied to every type are caught ("check: opaque rules for every type").
every problem, in the order handle, `deviceUUID`, `driverUUID`, size, memory type, buffer | the header lists the problems in that order, and the tests read them by position: `deviceUUID` before `driverUUID`, the size before the type, `deviceUUID` before `01743`. The two identifiers checked the other way round is caught ("check: driver before device").

@checks Nothing here needs a GPU, or Windows: the Windows rules are checked on Linux too, as this function only reads fields.

@hint
Work out once whether the type is one of the two Windows ones, and take the VUID's number from that. `std::array`s
compare with `!=`; `std::to_string` writes the numbers. The buffer's rule is a bitwise AND of `bufferHandleTypes` with
the exported type.

@pseudo
problems = an empty list
windows = exported.handleType is OPAQUE_WIN32 or OPAQUE_WIN32_KMT
if windows and exported.win32Handle is null:
    add "no handle: none was exported, or it was closed"
if not windows and exported.fd < 0:
    add "no file descriptor: none was exported,"
        + " or an import has taken it"
if windows or exported.handleType is OPAQUE_FD:
    vuid = "01743" if windows, else "01742"
    if the device arrays differ:
        add "the deviceUUIDs differ: an opaque handle crosses only"
            + " to the same device"
    if the driver arrays differ:
        add "the driverUUIDs differ: an opaque handle crosses only"
            + " to the same driver build"
    if import.allocationSize != exported.allocationSize:
        add "an allocation size of " + import's
            + ", not the exporter's " + exporter's
            + " (VUID-VkMemoryAllocateInfo-allocationSize-" + vuid + ")"
    if import.memoryTypeIndex != exported.memoryTypeIndex:
        add "memory type " + import's
            + ", not the exporter's " + exporter's
            + " (VUID-VkMemoryAllocateInfo-allocationSize-" + vuid + ")"
if import.bufferHandleTypes AND exported.handleType is 0:
    add "the buffer was not made for this handle type"
        + " (VUID-vkBindBufferMemory-memory-02985)"
return problems

@mine

@seen

## Step 9 · Export {think} `Core::Result<ExportableMemory> AllocateExportable(const Devices::Device& device, VkBuffer buffer, VkMemoryPropertyFlags properties, bool dedicated, VkExternalMemoryHandleTypeFlagBits handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT);   Core::Result<ExportedMemory> ExportMemoryFd(const Devices::Device& device, const ExportableMemory& memory);`

@job
`AllocateExportable` allocates memory for `buffer` that can later be exported as `handleType`: of the first memory
type the buffer allows with every property asked for, and a dedicated allocation when `dedicated` says so. It does not
bind it: the caller does. It fails with `FeatureUnsupported` when no memory type fits, and `VulkanCallFailed` when
`vkAllocateMemory` does. `ExportMemoryFd` exports such memory as an `OPAQUE_FD` file [[descriptor]] and returns an
`ExportedMemory`: the [[descriptor]] and everything an importer needs with it. It fails with `FeatureUnsupported` on a
device made without `VK_KHR_external_memory_fd`, and `VulkanCallFailed` when the export call fails.

@idea
1. **Exportable from the start.** Memory is made exportable when it is allocated, not afterwards: the allocation names
   the handle type it may leave as, in a `VkExportMemoryAllocateInfo` in its `pNext` chain. Memory allocated without
   it cannot be exported as that type (`VUID-VkMemoryGetFdInfoKHR-handleType-00671`). The type is the caller's,
   `OPAQUE_FD` unless given (the header's default), so the same function serves Windows (Step 11).
2. **A memory type the buffer allows, with what was asked for.** `vkGetBufferMemoryRequirements` gives the buffer's
   size and the types it allows, one bit for each type in `memoryTypeBits`; `vkGetPhysicalDeviceMemoryProperties`
   lists the GPU's types and their properties. The first type whose bit is set and that has every property asked for
   is the one: Vulkan lists the types so that earlier ones are preferable. That is the search
   `Device::FindMemoryType` ([Lesson 10](lesson:10#step-33), Step 33) makes, but it answers `NotSupported` when none
   fits, and this function must answer `FeatureUnsupported`. The device's `Handle()` and `PhysicalHandle()`
   ([Lesson 10](lesson:10#step-28), Step 28) give the two handles these calls need.
3. **Dedicated when asked.** A GPU may say an export of this memory must be a dedicated allocation (`DEDICATED_ONLY`,
   Step 7). The caller asks for one with `dedicated`, and the allocation then names the buffer in a
   `VkMemoryDedicatedAllocateInfo`, chained behind the export info. The import side is not covered: Step 10's import
   adds no such structure, so on a GPU that says `DEDICATED_ONLY` it is not enough.
4. **Allocated, not bound.** The size is the buffer's requirement. What comes back is the memory, the size and the
   type, the three the export needs; binding is the caller's. A failed `vkAllocateMemory` is an `Error` of
   `VulkanCallFailed` that keeps the call's `VkResult` ([Lesson 10](lesson:10#step-4), Step 4: an `Error` keeps one).
5. **The export command is an extension's.** `vkGetMemoryFdKHR` belongs to `VK_KHR_external_memory_fd`, so the device
   is asked for it by name with `vkGetDeviceProcAddr`, as `DeviceFunctions::Load` does
   ([Lesson 10](lesson:10#step-38), Step 38): a device made without the extension gives null, and a call through null
   crashes the program. Null is `FeatureUnsupported`.
6. **More than the [[descriptor]].** Step 4 found that the importer cannot learn the size or the memory type from the
   [[descriptor]] (for `OPAQUE_FD` it must not even ask: VUID 00674), and the compatibility table needs the exporter's
   identifiers. So the export returns all of them with the [[descriptor]], in an `ExportedMemory`; `QueryDeviceIds`
   (Step 7) gives the identifiers. Step 4's last figure is that structure.

@plan
1. In `ExternalMemory.cpp`, `AllocateExportable`: get the buffer's memory requirements with
   `vkGetBufferMemoryRequirements`, and the GPU's memory types with `vkGetPhysicalDeviceMemoryProperties` of the
   device's `PhysicalHandle()`.
2. Find the first memory type whose bit is set in the requirements' `memoryTypeBits` and whose `propertyFlags` hold
   every one of the properties asked for. If there is none, return `FeatureUnsupported` with
   `"no memory type the buffer allows has the properties asked for"`.
3. Fill a `VkExportMemoryAllocateInfo` naming the handle type given. If `dedicated` is set, fill a
   `VkMemoryDedicatedAllocateInfo` naming the buffer, and chain it behind the export info.
4. Fill a `VkMemoryAllocateInfo` with the export info in its chain, the requirements' size and the type found, and
   allocate with `vkAllocateMemory`. If that fails, return `VulkanCallFailed` with `"vkAllocateMemory for export"` and
   the call's result.
5. Return an `ExportableMemory` of the memory, the size and the type.
6. `ExportMemoryFd`: ask `vkGetDeviceProcAddr` for `"vkGetMemoryFdKHR"` and cast what it gives to
   `PFN_vkGetMemoryFdKHR`. If it is null, return `FeatureUnsupported` with
   `"the device was made without VK_KHR_external_memory_fd"`.
7. Fill a `VkMemoryGetFdInfoKHR` with the memory and `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT`, and call the
   command, writing the [[descriptor]] into a new `ExportedMemory`'s `fd` (its handle type is `OPAQUE_FD` already). If
   the call fails, return `VulkanCallFailed` with `"vkGetMemoryFdKHR"` and its result.
8. Copy the size and the memory type of the `ExportableMemory` into the export, set its identifiers to
   `QueryDeviceIds()` of the device's physical device, and return it.

@rules
== AllocateExportable
the memory type is the first whose bit is in the buffer's `memoryTypeBits` and whose `propertyFlags` hold all of `properties`; with none, `FeatureUnsupported` | the header: the first memory type the buffer's requirements allow with all of `properties`, and "FeatureUnsupported when no memory type fits". The test asks for the properties of the last type the buffer allows, so that some type fits on every GPU: a buffer made for export need not allow a type the CPU can map, and on the learner's GPU under Windows it allowed none (24 November). It checks the type is allowed, has the properties asked for, and that no earlier type fits; asked for `PROTECTED` as well, it expects `FeatureUnsupported`. Caught: any allowed type taken, any one of the properties accepted, and no refusal when none fits (`renders/mutations.out`, "allocate: any type", "allocate: properties any of", "allocate: none found not refused").
the allocation's size is the buffer's memory requirement, and the result holds the memory, that size and the type | the export and the tests read the three. The test expects `allocationSize` to be the requirements' size; twice the requirement is caught ("allocate: twice the requirement").
a `VkExportMemoryAllocateInfo` naming `handleType` is in the allocation's chain | the header; and the specification: an export asks only for a type the allocation named (`VUID-VkMemoryGetFdInfoKHR-handleType-00671`). Without it, every test that exports fails ("allocate: no export info").
`handleType` is the one asked for, `OPAQUE_FD` unless given | the header's default: the same allocation serves Windows (Step 11), and a call written for Linux reads as it did. Only on Windows do the tests ask for another type (`OPAQUE_WIN32`), so allocating for `OPAQUE_FD` whatever `handleType` says passes every test on Linux ("allocate: always OPAQUE_FD (passes)"): only the tests' Windows run can show that mistake, and it has not been run there with this mistake.
with `dedicated`, a `VkMemoryDedicatedAllocateInfo` for the buffer in the chain | the header: a `VkMemoryDedicatedAllocateInfo` for the buffer when `dedicated` is set. The specification's words for `DEDICATED_ONLY`: such buffers "must use the mechanisms defined by VkMemoryDedicatedRequirements and VkMemoryDedicatedAllocateInfo to create (or import) a dedicated allocation". The tests ask for a dedicated allocation only when the GPU says it must, and the course's GPU never does, so leaving it out passes every test here ("allocate: dedicated ignored (passes)"): checked only on a GPU that says `DEDICATED_ONLY`.
a failed `vkAllocateMemory` is `VulkanCallFailed`, with its result | the header: "the VkResult of vkAllocateMemory as VulkanCallFailed". No test makes the allocation fail, so a failure not returned passes every test ("allocate: a failure not returned (passes)"): checked only by reading it.
== ExportMemoryFd
`vkGetMemoryFdKHR` comes from `vkGetDeviceProcAddr`, and null is `FeatureUnsupported` | the header: "FeatureUnsupported when the device was made without VK_KHR_external_memory_fd (its vkGetMemoryFdKHR is null)". The test calls `ExportMemoryFd` on such a device; on Linux it does so in a child process, so a call through the null fails that test ("ExportMemoryFd crashed") instead of ending the run; on Windows there is no child process: the test framework, doctest, reports the access violation and, by its source (`third_party/doctest.h` calls `std::exit` after the report), ends the run there, which has not been run on Windows. The check left out is caught ("export: no pointer check").
the export asks for `OPAQUE_FD`, and a failed `vkGetMemoryFdKHR` is `VulkanCallFailed`, with its result | the header: "exported as an OPAQUE_FD file [[descriptor]]"; "the VkResult of vkGetMemoryFdKHR as VulkanCallFailed". The NT handle is Step 11's. No test makes the export fail, so a failure not returned passes every test ("export: a failure not returned (passes)"): checked only by reading it.
the result carries the [[descriptor]], `handleType` `OPAQUE_FD`, the size and the memory type of the `ExportableMemory`, and this device's `QueryDeviceIds` | the header: "with its size, type and the device's identifiers". The test across two devices checks the handle type, the size and the type before it imports: an import of the wrong size would be bound, and copied past its end. The size or the identifiers left out are caught ("export: size not carried", "export: [[ids]] not carried"). The course's GPU has one memory type, so a type left out is right by chance there: that mistake passes every test ("export: type not carried (passes)"), and is checked here only by reading it.

@checks The test of the memory type is skipped, saying so, on a GPU that cannot export and import this system's opaque memory handles; so are the three of Step 10.

@hint
`vkGetBufferMemoryRequirements`, and `vkGetPhysicalDeviceMemoryProperties` of `device.PhysicalHandle()`. "All of
`properties`" is `(flags & properties) == properties`, not `!= 0`. The function pointer: `vkGetDeviceProcAddr` returns
a generic pointer, cast with `reinterpret_cast` to `PFN_vkGetMemoryFdKHR`. The structure for the export is
`VkMemoryGetFdInfoKHR`, and the [[descriptor]] comes back in an `int`.

@pseudo
AllocateExportable(device, buffer, properties, dedicated, handleType):
    requirements = vkGetBufferMemoryRequirements(device, buffer)
    memory = vkGetPhysicalDeviceMemoryProperties(the physical device)
    type = the first index whose bit is in requirements.memoryTypeBits
           and whose propertyFlags hold all of properties
    if there is none:
        return Error(FeatureUnsupported, "no memory type the buffer"
                     + " allows has the properties asked for")
    only = VkMemoryDedicatedAllocateInfo: sType, buffer
    exportInfo = VkExportMemoryAllocateInfo: sType,
                 handleTypes = handleType,
                 pNext = &only if dedicated, else null
    allocate = VkMemoryAllocateInfo: sType, pNext = &exportInfo,
               requirements.size, memoryTypeIndex = type
    result = vkAllocateMemory(device, &allocate, ...)
    on failure: return Error(VulkanCallFailed,
                             "vkAllocateMemory for export", result)
    return { the memory, requirements.size, type }

ExportMemoryFd(device, memory):
    getFd = vkGetDeviceProcAddr(device, "vkGetMemoryFdKHR"),
            cast to PFN_vkGetMemoryFdKHR
    if getFd is null:
        return Error(FeatureUnsupported, "the device was made"
                     + " without VK_KHR_external_memory_fd")
    info = VkMemoryGetFdInfoKHR: sType, memory.memory, OPAQUE_FD
    out = an ExportedMemory             (handleType is OPAQUE_FD)
    result = getFd(device, &info, &out.fd)
    on failure: return Error(VulkanCallFailed, "vkGetMemoryFdKHR", result)
    out.allocationSize, out.memoryTypeIndex = memory's
    out.ids = QueryDeviceIds(the physical device)
    return out

@mine

@seen

## Step 10 · Import {think} `Core::Result<VkDeviceMemory> ImportMemoryFd(const Devices::Device& device, ExportedMemory& exported, VkExternalMemoryHandleTypeFlags bufferHandleTypes);`

@job
`ImportMemoryFd` turns an export (Step 9's `ExportedMemory`, from another device or another process) into memory of
this device, for a buffer made with `bufferHandleTypes`. It refuses, with `InvalidArgument`, an import that breaks a
rule of Step 8, before Vulkan sees it; it fails with `VulkanCallFailed` when `vkAllocateMemory` does; and on success it
returns the memory, the caller's to bind and to free, and marks the [[descriptor]] as taken.

@idea
1. **The check comes first.** Vulkan does not catch everything: Step 4's import of half the size was accepted by
   `vkAllocateMemory`, and the exporter's identifiers reach no one but this code. So the function describes the import
   it is about to make as a `MemoryImport`: the exporter's size and type (the only source there is), this device's
   identifiers from `QueryDeviceIds` (Step 7), and the buffer's handle types. `ValidateMemoryImport` (Step 8) gives
   the list of what is wrong with it. Here it can find no [[descriptor]], other identifiers, or a buffer not made for
   the handle; the size and type cannot be wrong, being the exporter's, and those rules stay in Step 8 for a caller
   who makes the allocation itself.
2. **Refused with every problem.** Any problem means nothing is imported, and the error says all of them at once:
   `InvalidArgument`, its detail the problems joined by `"; "`.
3. **The import is an allocation.** Vulkan imports memory in `vkAllocateMemory`, with a `VkImportMemoryFdInfoKHR` in
   the chain naming the handle type and the [[descriptor]], and the exporter's size and type (VUID 01742).
4. **The [[descriptor]] changes hands exactly once.** Only a successful import takes it (the specification: ownership
   passes on "a successful import"); then the function marks it gone, `-1`, so that no one imports or closes it again.
   After a refusal or a failed allocation it is still the caller's: Step 4 measured a pipe's [[descriptor]] still open
   after a failed import. That is why `exported` is not `const` here.

The figure is that order, with its two ways out.

@figure import_flow

@plan
1. In `ExternalMemory.cpp`, `ImportMemoryFd`: make a `MemoryImport` of the export's allocation size and memory type,
   this device's identifiers (`QueryDeviceIds()` of its `PhysicalHandle()`), and the buffer handle types given.
2. Ask `ValidateMemoryImport()` about the export and that import. If it lists any problem, join them all, with
   `"; "` between each two, and return `InvalidArgument` with that text.
3. Fill a `VkImportMemoryFdInfoKHR` with the export's handle type and [[descriptor]], and a `VkMemoryAllocateInfo` with
   it in the chain and the export's size and memory type.
4. Allocate with `vkAllocateMemory`. If that fails, return `VulkanCallFailed` with
   `"vkAllocateMemory importing a file descriptor"` and its result, the export's `fd` left as it is.
5. Set the export's `fd` to `-1`, and return the memory.

@rules
the check first: `ValidateMemoryImport` with a `MemoryImport` of the exporter's size and type, this device's `QueryDeviceIds`, and `bufferHandleTypes` | the header: "First ValidateMemoryImport, with this device's identifiers and the exporter's size and type". Vulkan never sees the exporter's identifiers, and accepted a buffer not made for the handle until the bind (Step 4). The check skipped is caught (`renders/mutations.out`, "import: check skipped").
any problem: `InvalidArgument`, its detail every problem joined by `"; "`, and nothing imported | the header: any problem is `InvalidArgument`, its detail the problems joined by `"; "`, and nothing is imported. The test refuses an export from "another driver" into a buffer of no handle types, and expects `InvalidArgument`, `driverUUID` in the detail, and `"; "` between the two problems; only the first problem given is caught ("import: first problem only").
the import allocates the exporter's `allocationSize` and `memoryTypeIndex`, its chain a `VkImportMemoryFdInfoKHR` of the export's handle type and `fd` | the specification: for an `OPAQUE_FD` made by Vulkan, the size and type "must match those specified when the payload being imported was created" (VUID 01742); the caller has no other source for them. Half the size is caught ("import: half the size"): as Step 4 measured, the bind of such an import is reported (`VUID-vkBindBufferMemory-None-10741`, layer 1.4.357: "the VkDeviceMemory is not large enough"); under the tests the messenger stops the reported bind, and the test across two devices finds `vkBindBufferMemory` returning `VK_ERROR_VALIDATION_FAILED_EXT`, -1000011001 (`renders/keep/import_half_the_size.txt`).
a failed `vkAllocateMemory` is `VulkanCallFailed`, with its result | the header: "VulkanCallFailed with vkAllocateMemory's VkResult". The test gives a pipe's [[descriptor]], with the exporter's size and type so that the check passes, and expects `VulkanCallFailed` (Step 4: `VK_ERROR_INVALID_EXTERNAL_HANDLE`); that failure called `InvalidArgument` is caught ("import: Vulkan refusal as InvalidArgument"). The test makes the [[descriptor]] with POSIX's `pipe()`: on Windows, where an import takes an NT handle, that test is skipped.
`exported.fd` becomes -1 after a successful import, and only then | the header: "On success the [[descriptor]] is Vulkan's: exported.fd becomes -1. On a failed vkAllocateMemory it is still the caller's". The test across two devices expects -1 after its import; the two refusal tests expect the [[descriptor]] they gave. Caught: the `fd` kept after success, taken on a refusal, and taken before the call ("import: fd kept", "import: fd taken on refusal", "import: fd taken before the call").

@checks On Windows, the test across two devices and the test of an import the check refuses go through Step 11's pair instead, so there they pass only from Step 11; the test of an import Vulkan refuses (a pipe's [[descriptor]]) is skipped. On the learner's Windows run with the reference code (24 November), the refusal test passed and the pipe's test was skipped. The test across two devices failed there ("Done when" says why). It is also skipped on a GPU that shares this memory only as a dedicated allocation: this lesson's imports take none.

@hint
`VkImportMemoryFdInfoKHR` takes the handle type and the `int`. Join the problems with a loop that puts `"; "` before
every one but the first. `exported` is not `const`: this function writes its `fd`.

@pseudo
import = a MemoryImport of exported.allocationSize,
         exported.memoryTypeIndex,
         QueryDeviceIds(this device's physical device),
         bufferHandleTypes
problems = ValidateMemoryImport(exported, import)
if problems is not empty:
    return Error(InvalidArgument, the problems joined by "; ")
importInfo = VkImportMemoryFdInfoKHR: sType,
             handleType = exported.handleType, fd = exported.fd
allocate = VkMemoryAllocateInfo: sType, pNext = &importInfo,
           the exporter's allocationSize and memoryTypeIndex
result = vkAllocateMemory(device, &allocate, ..., &memory)
on failure: return Error(VulkanCallFailed,
            "vkAllocateMemory importing a file descriptor", result)
exported.fd = -1                         (Vulkan's now)
return memory

@mine

@seen

## Step 11 · Windows: an NT handle {think} `Core::Result<ExportedMemory> ExportMemoryWin32(const Devices::Device& device, const ExportableMemory& memory);   Core::Result<VkDeviceMemory> ImportMemoryWin32(const Devices::Device& device, const ExportedMemory& exported, VkExternalMemoryHandleTypeFlags bufferHandleTypes);`

@job
The same export and import on Windows, through an NT handle (Step 5's last decision). `ExportMemoryWin32` exports
memory allocated for `OPAQUE_WIN32` (`AllocateExportable`'s `handleType`) as an NT handle in `win32Handle`, with the
size, the type and the identifiers. `ImportMemoryWin32` imports such an export into this device, after Step 10's
check. On Windows, `ExportMemoryWin32` answers `FeatureUnsupported` for a device made without
`VK_KHR_external_memory_win32`; built for anything else, both always answer `FeatureUnsupported`. Only that last answer
could be run here: the Windows code was compiled for Windows with MinGW's g++, to an object that was not linked
(`renders/windows.sh`, `renders/windows.out`). It ran once on Windows, the reference's, on the learner's GPU: "Done
when" says what passed.

@idea
1. **Two functions on every system.** `vkGetMemoryWin32HandleKHR` and `HANDLE` exist only on Windows, and `vulkan.h`
   leaves out the declarations that need them. So the Windows code sits under `#ifdef _WIN32`, while the two
   functions exist on every system and answer at run time where they cannot work, as `ExportMemoryFd` (Step 9) does
   on a device without its extension. Code that calls them builds everywhere, and learns at run time.
2. **Windows' headers, in this one file.** The declarations are in `vulkan_win32.h`, which uses Windows' types
   (`HANDLE` among them) without including the header that defines them: `windows.h` must come first.
   `vulkan.h` itself does it in that order when a build asks it for Windows. They go in this `.cpp` alone, not in a
   header every file sees, because `windows.h` brings in much of Windows and defines macros with ordinary names:
   `near` and `far` (measured here, with MinGW's: `renders/windows.out`), and in Microsoft's Windows SDK `min` and
   `max` too, unless `NOMINMAX` is defined (Microsoft's was not checked here; MinGW's `windows.h`, measured in the
   same file, defines neither in C++). Defining `WIN32_LEAN_AND_MEAN` and
   `NOMINMAX` before it keeps that down. This is also why the header's `win32Handle` is a `void*`: so that the header
   needs no Windows header.
3. **The export: Step 9's, through a handle.** The same lookup with `vkGetDeviceProcAddr`, now for
   `vkGetMemoryWin32HandleKHR`; the same answer, `FeatureUnsupported`, when it is null. It asks for `OPAQUE_WIN32`,
   puts the `HANDLE` in `win32Handle`, leaves `fd` at -1, and carries the size, the type and the identifiers, for the
   same reasons as Step 9's.
4. **The import: Step 10's check, the opposite ownership.** The same check first: Step 8 holds `OPAQUE_WIN32` to the
   same identifiers, and VUID 01743 to the exporter's size and type. But an import from a Windows handle does not take
   the handle: "Importing memory object payloads from Windows [[handles]] does not transfer ownership of the handle to the
   Vulkan implementation." So `exported` is `const`, nothing about the handle changes, and the caller closes it with
   `CloseHandle`. It may do so as soon as the import is made: "For handle types defined as NT [[handles]], the imported
   memory object holds a reference to its payload." The test does exactly that, then reads and writes the memory.
5. **Only one half runs here.** On Linux, the answers for every other system run, and one test checks them. The
   Windows half was compiled with MinGW's g++ to an object, not linked, not run.

@plan
1. At the top of `ExternalMemory.cpp`, after the framework's includes, only when `_WIN32` is defined: define
   `WIN32_LEAN_AND_MEAN` and then `NOMINMAX`, each only if it is not defined yet, then include `windows.h` and then
   `vulkan/vulkan_win32.h`.
2. `ExportMemoryWin32`, the Windows half: ask `vkGetDeviceProcAddr` for `"vkGetMemoryWin32HandleKHR"` and cast it to
   `PFN_vkGetMemoryWin32HandleKHR`. If it is null, return `FeatureUnsupported` with
   `"the device was made without VK_KHR_external_memory_win32"`.
3. Fill a `VkMemoryGetWin32HandleInfoKHR` with the memory and `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT`, and
   call the command into a `HANDLE`. If it fails, return `VulkanCallFailed` with `"vkGetMemoryWin32HandleKHR"` and its
   result.
4. Return an `ExportedMemory` whose handle type is `VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT`, with the handle
   in `win32Handle`, its `fd` left at `-1`, the memory's size and type, and `QueryDeviceIds()` of the physical device.
5. `ImportMemoryWin32`, the Windows half: the check exactly as in Step 10 (`InvalidArgument`, the problems joined by
   `"; "`). Then a `VkImportMemoryWin32HandleInfoKHR` with the export's handle type and its handle, turned back into a
   `HANDLE`, in the chain of a `VkMemoryAllocateInfo` of the export's size and type, and `vkAllocateMemory`. If that
   fails, return `VulkanCallFailed` with `"vkAllocateMemory importing an NT handle"` and its result; otherwise return
   the memory, the handle untouched.
6. The half for every other system: `ExportMemoryWin32` returns `FeatureUnsupported` with
   `"NT handles are Windows only: on Linux, ExportMemoryFd"`, and `ImportMemoryWin32` the same with
   `"NT handles are Windows only: on Linux, ImportMemoryFd"`. Mark each parameter as unused, so that the compiler does
   not warn.

@rules
`windows.h` before `vulkan/vulkan_win32.h`, both only when `_WIN32` is defined | `vulkan_win32.h` uses `HANDLE` and Windows' other types without including `windows.h`, and `vulkan.h` includes the two in that order when asked for Windows; on any other system neither exists. Checked by building for Windows: compiled here to an object with MinGW's g++, not linked (`renders/windows.out`). No test or mutation sees it on Linux, where these lines are not compiled.
on Windows, `ExportMemoryWin32` takes `vkGetMemoryWin32HandleKHR` from `vkGetDeviceProcAddr`, and null is `FeatureUnsupported` | the header: "FeatureUnsupported when built for anything but Windows, or when the device was made without VK_KHR_external_memory_win32 (its vkGetMemoryWin32HandleKHR is null)". The test checks this answer on Windows: it passed there with the reference (24 November). Here, checked only by reading it.
on Windows, the export asks for `OPAQUE_WIN32` and returns the `HANDLE` in `win32Handle`, `handleType` `OPAQUE_WIN32`, `fd` left at -1, the size, the type and this device's `QueryDeviceIds`; a failed `vkGetMemoryWin32HandleKHR` is `VulkanCallFailed` | the header: "exported as an OPAQUE_WIN32 NT handle, in win32Handle, with its size, type and the device's identifiers"; Step 8 looks for this type's handle in `win32Handle`. On Windows the test across two devices checks the handle type, a handle that is not null, the size and the type before it imports. Not run here: checked only by reading it.
on Windows, `ImportMemoryWin32` makes Step 10's check the same way (`InvalidArgument`, the problems joined by `"; "`), then allocates the exporter's size and type with a `VkImportMemoryWin32HandleInfoKHR` of the export's handle type and handle; a failed `vkAllocateMemory` is `VulkanCallFailed` | the header: "First ValidateMemoryImport, as ImportMemoryFd does"; for `OPAQUE_WIN32` the identifiers "Must match" too, and 01743 holds the import to the exporter's size and type. On Windows the refusal test runs through an NT handle: it passed there with the reference, an export and a refused import (24 November). Not run here.
`exported` is `const`, and the import leaves `win32Handle` as it is | the header: the handle stays the caller's either way, which is why `exported` is `const`; the specification: "Importing memory object payloads from Windows [[handles]] does not transfer ownership of the handle to the Vulkan implementation." On Windows the test checks the handle is still there after its import. Not run here: checked only by reading it.
built for anything but Windows, `ExportMemoryWin32` and `ImportMemoryWin32` answer `FeatureUnsupported` | the header: "Built for anything but Windows, ExportMemoryWin32 and ImportMemoryWin32 answer FeatureUnsupported". On Linux the test checks both codes: this is the part of the step that ran here. Either answering another code is caught (`renders/mutations.out`, "win32: export off Windows answers otherwise", "win32: import off Windows answers otherwise").

@checks On Windows this step also makes two of Step 10's tests pass, the test across two devices and the test of an import the check refuses, which use this pair there; and this step's own test checks `ExportMemoryWin32` on a device without the extension, instead of the answers off Windows. On Windows, with the reference (24 November): this step's own test and the refusal test passed; the test across two devices had not reached the export ("Done when").

@hint
`PFN_vkGetMemoryWin32HandleKHR`, `VkMemoryGetWin32HandleInfoKHR`, `VkImportMemoryWin32HandleInfoKHR`. The framework's
`win32Handle` is a `void*` so that its header needs no Windows header: a `HANDLE` goes into it as it is, and comes back
out with `static_cast<HANDLE>`. In the `#else` half the parameters are unused: cast each to `void` to keep the compiler
quiet. "Only if not yet defined" is an `#ifndef` around each `#define`: a build that defines one already
(`-DWIN32_LEAN_AND_MEAN`) would otherwise get a "redefined" warning (GCC's, measured here: `renders/windows.out`). `windows.h` defines `near` and `far` as macros: do not name a
variable either in this file.

@pseudo
at the top, after the framework's includes:
    #ifdef _WIN32
        WIN32_LEAN_AND_MEAN, then NOMINMAX: each defined if not yet
        include <windows.h>, then <vulkan/vulkan_win32.h>
    #endif

ExportMemoryWin32(device, memory):
    #ifdef _WIN32
        getHandle = vkGetDeviceProcAddr(device,
                    "vkGetMemoryWin32HandleKHR"),
                    cast to PFN_vkGetMemoryWin32HandleKHR
        if getHandle is null:
            return Error(FeatureUnsupported, "the device was made"
                         + " without VK_KHR_external_memory_win32")
        info = VkMemoryGetWin32HandleInfoKHR: sType, memory.memory,
               OPAQUE_WIN32
        out = an ExportedMemory, out.handleType = OPAQUE_WIN32
        handle = a null HANDLE
        result = getHandle(device, &info, &handle)
        on failure: return Error(VulkanCallFailed,
                    "vkGetMemoryWin32HandleKHR", result)
        out.win32Handle = handle           (the caller's to close)
        out.allocationSize, out.memoryTypeIndex = memory's
        out.ids = QueryDeviceIds(the physical device)
        return out
    #else
        return Error(FeatureUnsupported,
               "NT handles are Windows only: on Linux, ExportMemoryFd")
    #endif

ImportMemoryWin32(device, exported, bufferHandleTypes):
    #ifdef _WIN32
        the check of Step 10, the same way:
            any problem: Error(InvalidArgument, joined by "; ")
        importInfo = VkImportMemoryWin32HandleInfoKHR: sType,
                     handleType = exported.handleType,
                     handle = exported.win32Handle, as a HANDLE
        allocate = VkMemoryAllocateInfo: sType, pNext = &importInfo,
                   the exporter's allocationSize and memoryTypeIndex
        result = vkAllocateMemory(device, &allocate, ..., &memory)
        on failure: return Error(VulkanCallFailed,
                    "vkAllocateMemory importing an NT handle", result)
        return memory          (win32Handle untouched: the caller's)
    #else
        return Error(FeatureUnsupported,
               "NT handles are Windows only: on Linux, ImportMemoryFd")
    #endif

@mine

@seen On Linux both answer `FeatureUnsupported`, which one test checks. The Windows half was compiled here with MinGW's g++ only. It first ran on the learner's Windows PC on 24 November ("Done when").

# Run the tests

## Step 12 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 79)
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
An import Vulkan refuses imports nothing, and the fd stays the caller's | failed
Exportable memory is of a type the buffer allows, with what was asked for | the type

**Done when** all 16 pass, and `TestEngine.bat 79 upto` passes too. Nine need a GPU. Four of those share memory
through this system's own handle, a file [[descriptor]] on Linux and an NT handle on Windows: on a GPU that cannot
share it they are skipped, with "the GPU cannot export and import this system's opaque memory [[handles]]" beside them.
One of the four imports a [[descriptor]] made with POSIX's `pipe()`, so on Windows, where an import takes an NT
handle, it is skipped and three run. The test across two devices is also skipped on a GPU that shares such memory only
as a dedicated allocation, with "the GPU shares this memory only as a dedicated allocation, which the course's import
does not make" beside it: this lesson's imports take no `VkMemoryDedicatedAllocateInfo`. The course's GPU does not ask
for one; whether the learner's does is not known yet.
On Linux all four ran here, on the course's GPU. The Windows half of this lesson's code, and of its tests, was
compiled here to objects with MinGW's g++ (`renders/windows.out`), not linked.

On Windows the tests ran once, on 24 November. The learner's AMD Radeon RX 9070 XT ran them, built with MSVC, with the
reference code as the engine. 13 passed and the pipe's test was skipped. Two failed: the test across two devices and the
test of the memory type. Both said "no memory type the buffer allows has the properties asked for".

Both had asked for memory the CPU can map. A buffer made for export need not allow such memory. On that GPU it allowed
none. So both tests changed:

- The test across two devices now has each device's GPU write and read the bytes. A transfer command writes them. A
  copy into a buffer the CPU can read reads them back.
- Between the two devices, the buffer is handed to `VK_QUEUE_FAMILY_EXTERNAL` and back. That is the specification's
  queue family ownership transfer.
- The CPU waits for each device's work to finish before the other device starts. That wait orders the two, so no
  semaphore is needed.
- The test of the memory type now asks for the properties of a type the buffer does allow.

Both pass here. The changed tests have not run on Windows yet.

The two processes of Step 3 were measured on Linux; the tests
use two devices in one process. The test of a device without the extension runs `ExportMemoryFd` in a child process
on Linux, so that calling the null `vkGetMemoryFdKHR` fails that test instead of ending the run. On Windows it runs in
the tests' own process: there doctest reports such a crash and then, by its source, ends the run.

Of 43 small changes to the reference code for this lesson, 37 were caught by a test that failed, and none crashed the
run, all on Linux (the maintainer's `renders/mutations.py` and `renders/mutations.out`). Eight of the 43 came with
Windows: five to Step 8's Windows rules, two to Step 11's answers off Windows and one to Step 9's `handleType`. The
first seven were caught here; the eighth, `AllocateExportable` asking for `OPAQUE_FD` whatever `handleType` says, can
be seen only on Windows, where the tests ask for `OPAQUE_WIN32`, and was not run there. The Windows code itself is not
compiled on Linux, so no change to it could be run here. The other five missed cannot be seen on the course's GPU or
by its tests: `dedicatedOnly` never read, and no dedicated allocation when one is asked for, where the GPU never says
`DEDICATED_ONLY`; a failed `vkAllocateMemory` and a failed `vkGetMemoryFdKHR` not returned, where no test makes either
fail; and the memory type not carried with the export, where the GPU has one memory type, so the default is the right
one. Three of the 37 were caught because the tests watch the validation layer (1.4.357), and their messenger stops a
call it reports: the buffer's usage left out of the question, a usage of 0, which Vulkan forbids
(`VUID-VkPhysicalDeviceExternalBufferInfo-None-09500`); the answer's `sType` left out; and the import of half the
size, whose bind the layer reports (`VUID-vkBindBufferMemory-None-10741`). Without the layer, lavapipe binds that
import and every read the test makes comes out right (`renders/pipe/half.out`).

@box At work
This is how a frame can cross from one process to another without a copy: a decoder's process exports each frame's
memory, and the process that draws imports it. Which handle depends on who is on the other side, by Step 4's table:
between devices on the same GPU with the same driver build, `OPAQUE_FD`; from another driver or another API, `DMA_BUF`, which has no restriction on
the identifiers. And where semaphores can be shared, each frame's handover is ordered on the GPU, not by one process
waiting for the other.
@end

# Where this shows up next

- [Lesson 80](lesson:80) is timestamp queries.
