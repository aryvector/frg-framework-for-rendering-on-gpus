lesson: 47
title: Pipeline caching
emoji: 🗃️
kind: Engine
time: about two hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.

# Warm-up

One fixit from Lesson 46, about ten minutes. A colleague's fade is too dark in the middle and wrong at its ends: before
you open a hint, say whether the number the shader writes is a stored number or an amount of light.

@fixit 46a

# Before you start

@outcome
Keeping the driver's compiling between two runs of a program, with a pipeline cache saved to a file and loaded from it.
Measured on the course's GPU: what building pipelines costs with a cache and without one, what the saved file holds,
what Vulkan does with a file from another driver or with bytes that are no cache at all, and what the framework logs
at each start. Your FRG gains `InspectCache`, which judges a file before it is used, `PipelineCache` (create, save,
load) and the builder's two `SetCache`: nine functions, and 15 tests, 7 of which need a GPU.

**Time:** about two hours: ten minutes of warm-up, forty of reading with measurements, then five steps, each checked.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a pipeline cache is for {background}

When a pipeline is built, the driver turns its SPIR-V into the GPU's own instructions (Lesson 02, Step 6). That work is
done again at every start of the program, for every pipeline, unless the driver can find it from an earlier run. A
`VkPipelineCache` is the driver's store for that work: pipelines built through it may leave their compiled code in it,
and a pipeline built later through the same cache may take it from there instead of compiling again. The cache lives in
memory, so it is gone when the program ends, unless the program saves it.

A {{pipeline cache|pipeline-cache|pipeline caches,VkPipelineCache|The driver's store of compiled pipeline code, a VkPipelineCache. Pipelines built through it may leave their code in it and later ones take it from there; saved with vkGetPipelineCacheData and loaded with vkCreatePipelineCache, it lasts from one run of a program to the next. What a driver keeps in it is the driver's choice: the course's GPU keeps nothing.}}
is the name for both: the object, and the file it is saved to. A program keeps one through its runs like this:

@figure lifecycle

The bytes saved are the driver's own, and only the driver that saved them can use them: Steps 3 and 4 are about how a
program tells. Lesson 21, Step 1 showed a pipeline built in under a millisecond on the course's GPU, and said a hardware
GPU's driver does more work at that point. That work is what a cache keeps.

## Step 2 · Measured: nothing is faster here {background}

Twenty pipelines, from the same two shaders with four blend modes and five depth tests, built four ways: with no cache;
through a new, empty cache; through that same cache again; and through a cache created from the first one's saved bytes.
Three rounds of each, on the course's GPU with the course's reference code for FRG, under validation layer 1.4.357
(wall-clock milliseconds, measured on 23 November 2026 with nothing else running on the machine):

@terminal renders/make.out 5-11

No column is faster than the others beyond the spread between rounds of one column. Here the first number, the first
twenty pipelines the program builds, is the largest; it comes before any cache is used, so it says nothing for or
against one. The saved bytes are 32 every time, however many pipelines went through the cache: the course's GPU keeps nothing in a
pipeline cache. So on this GPU a pipeline cache saves no time at all, and nothing in this lesson can show it saving
time. What a hardware GPU's driver keeps, and how much time that saves, was not measured here. What this lesson can
measure, and test, is everything around the saving: the file, its header, what happens when it is foreign, and what
the framework says.

## Step 3 · The saved bytes and their header {background}

What `vkGetPipelineCacheData` gives is a
{{cache blob|cache-blob|cache blob,cache blobs|The bytes vkGetPipelineCacheData gives for a pipeline cache: a 32-byte header naming the GPU and driver that saved them (size, version, vendorID, deviceID, pipelineCacheUUID), then whatever the driver keeps, in its own format.}}:
a header that Vulkan defines, then the driver's own data in a format only it knows. The header is 32 bytes, five fields
in this order:

@figure header

The course's GPU's own properties (`VkPhysicalDeviceProperties`: `vendorID`, `deviceID`, `driverVersion`,
`pipelineCacheUUID`), and the header read back from the bytes Step 2 saved:

@terminal renders/make.out 1-4

@terminal renders/make.out 12-14

The vendor, the device and the UUID in the header are the device's own. The UUID here is text: the first 16
characters of the driver package's version, 25.2.8-0ubuntu0.24.04.4 (the installed Mesa), cut off after "0ubuntu0.".
So on this GPU the UUID changes when Mesa's own version, 25.2.8, changes, and every cache saved before such an update
becomes foreign; an update that changes only what follows "0ubuntu0.", to 24.04.5 say, would leave it as it is, and
one to a new Ubuntu revision, 0ubuntu1, would not. Neither kind of update was made here. The specification calls the UUID "a universally unique identifier for the device"; what a driver
puts in it, and when it changes, is the driver's choice, and only this one was looked at.

## Step 4 · Bytes from somewhere else {background}

The specification says what happens when the saved bytes do not fit the device: "If the [[pipeline]] cache data is
incompatible (as defined below) with the device, the [[pipeline]] cache will be initially empty." Measured, with the saved
bytes' last UUID byte changed, standing in for another driver's UUID, and with 100 bytes of the letter x, given
straight to `vkCreatePipelineCache`, with the course's validation layer (1.4.357):

@terminal renders/make.out 23-24

@terminal renders/make.out 27-28

Both succeed, the layer says nothing, and the cache holds 32 bytes, the header alone. On this GPU every cache does, so
whether the driver used the bytes or threw them away cannot be seen here. The first stands in for bytes another driver
saved, which a program may give (the specification says what then happens); the second is not allowed: Vulkan asks that the bytes given "must have been retrieved from
a previous call to `vkGetPipelineCacheData`" (VUID-VkPipelineCacheCreateInfo-initialDataSize-00769), and a file of x's
never was. That nothing goes wrong is not luck: the specification adds, in a note, that "providing invalid [[pipeline]]
cache data as input to any Vulkan API commands will result in the provided [[pipeline]] cache data being ignored". It is
still not allowed, and the layer does not check it, so the framework looks at the header first, with `InspectCache`, and
hands Vulkan only bytes whose header is this device's. It also gives a reason. Measured on the saved bytes, on copies
with one field changed, on one cut short, and on 100 x's:

@terminal renders/make.out 15-22

A {{cache verdict|cache-verdict|cache verdict,cache verdicts|What InspectCache says of a cache blob against the device that would load it: Usable, or why not (TooSmall, BadHeaderSize, BadVersion, WrongVendor, WrongDevice, WrongUuid).}}
is FRG's name for that answer. Without it, a cache that stopped working after a driver update would just be a
slower start, with nothing in the log to say why.

## Step 5 · Never a reason to stop {background}

A program's first run has no cache file. A driver update can make every old one foreign (Step 3). A crash while saving can leave
one cut short. None of these is a reason for a program not to start: each only costs the time the cache would have
saved, once. So `PipelineCache::FromFile` never fails because of the file. It says what it found, as a Warning, and
starts with an empty cache. Measured with the reference code, a cache saved and then loaded, then loaded from two altered
copies, from a file of 100 x's, and from a file that is not there (validation layer 1.4.357):

@terminal renders/make.out 35-42

Only `SaveToFile` can fail because of a file: a folder that does not exist, or one the program may not write to. That
is an error, logged once where it happens: the next run will start empty, and the person reading the log should know
why.

## Step 6 · The driver's own cache {background}

Mesa, the driver of the course's GPU, can also keep compiled shaders of its own in a folder on disk, whatever the
program does. That could hide what a [[pipeline]] cache saves: a pipeline already in Mesa's folder might be quick with or
without one. So the same three rounds were run twice more, each as a program of its own: once with Mesa's cache in a
new, empty folder (`MESA_SHADER_CACHE_DIR`), and once with it turned off (`MESA_SHADER_CACHE_DISABLE=true`):

@terminal renders/make.out 43-54

Mesa did use its folder: 6 files were written into it. But still no column is faster than another beyond the spread
between rounds, and the runs vary more than the columns: in this run the slowest number in these two tables, 8.5 ms, is the last
round of the cache loaded from its blob with Mesa's cache turned off, whose other two rounds took 4.0 and 4.4 ms. On this GPU these small pipelines are quick to compile in any case, twenty in 3.5 to 8.5 ms in these rounds. What
Mesa's own cache saves them was not looked into further.

## Step 7 · One thread at a time, or many {background}

A [[pipeline]] cache may be used by several threads at once: the specification says its use "is internally synchronized,
and the same [[pipeline]] cache object can be used in multiple threads simultaneously". A program that uses each cache from one
thread at a time can say so with the flag `VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT`, and "the
implementation may skip any unnecessary processing needed to support simultaneous modification from multiple threads
where allowed". The flag needs Vulkan 1.3's `pipelineCreationCacheControl` feature, which FRG's `DeviceBuilder` never asks for:

@terminal renders/make.out 29-34

The layer (1.4.357, the course's) reports VUID-VkPipelineCacheCreateInfo-pipelineCreationCacheControl-02892 when the
feature is not enabled, and nothing when it is, asked for with a `VkPhysicalDeviceVulkan13Features` of your own given to
`DeviceBuilder::AddExtensionStruct` ([Lesson 06](lesson:6)).

Is a cache still made without the feature? That is decided by the program's messenger, not by the layer alone. The run
above made its device the way the tests do, with the tests' own messenger, which returns `VK_TRUE` so that the layer
skips every call it reports: there `vkCreatePipelineCache` returns `VK_ERROR_VALIDATION_FAILED`, no cache is made, and
`Create` returns that as a `VulkanCallFailed` error. FRG's own messenger returns `VK_FALSE`: the layer reports 02892
and lets the call go on to the driver. Measured with a small plain-Vulkan program (renders/messenger47.cpp), the same
flag on a device without the feature, once with a messenger of each kind:

@terminal renders/messenger47.out 2-6

With `VK_FALSE`, the course's GPU made the cache and returned `VK_SUCCESS`; what another driver does there was not
measured. FRG's `Create` and `MakePipelineCacheCreateInfo` take the flag;
the default, 0, is right on every device.

# Part 2 · Where the code goes

## Step 8 · The files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Pipelines/Pipeline.cpp` (yours, from Lesson 21) | `InspectCache`, `MakePipelineCacheCreateInfo`, and `PipelineCache`'s five: `Create`, `Handle`, its deleter, `SaveToFile`, `FromFile` | 9 to 12 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21; Lesson 45 last added to it) | the two `SetCache` | 13 |

Both files are Lesson 21's, so both already have the module's namespace, `FRG::Pipelines`, which every function of
this lesson goes inside (frg/src/README.md: every `.cpp` puts its definitions in its module's namespace and names
the other modules it uses with `using namespace` lines above it). `Pipeline.cpp` names only `FRG::Core` so far;
Step 10's functions take a `Device` and log, and Step 10 says what that adds at the top of the file.

`Pipeline.hpp` already declares all of it, with `CacheHeader`, `CacheVerdict` and `PipelineCache`; nothing in it is
new to you except what this lesson writes. Run `TestEngine.bat 47` (Linux: `./TestEngine.sh 47`) before writing
anything. All 15 tests wait, for nine functions:

@terminal sim/step-0.txt 36-54

`CacheDeleter`, declared inside `PipelineCache`, is the cache's deleter, as Lesson 21's `PipelineDeleter` is the
pipeline's. Eight of the
tests need no GPU; seven need one, and none of them draws.

# Part 3 · Build it

## Step 9 · The verdict {quick} `CacheVerdict InspectCache(std::span<const std::byte> blob, const CacheHeader& device) noexcept;`

@job
`InspectCache` goes in `Pipeline.cpp`, after Lesson 21's functions. It is given a blob, bytes of any length that may be
a cache file cut short or no cache at all, and `device`, the `CacheHeader` this device writes. It answers with a
`CacheVerdict`: `Usable`, or the first reason the blob cannot be used here (Step 4's table has one of each). It cannot
fail, calls no Vulkan function, and logs nothing.

@idea
1. **The length, before anything is read.** The header is 32 bytes (Step 3). A blob with fewer cannot hold one, and
   reading a field from it would read past its end, so the length is checked first, before a single byte is touched.
   Exactly 32 is fine: a header with no driver data after it is what an empty cache saves, and Step 2 measured 32 bytes
   every time on the course's GPU.
2. **The fields, copied out.** The five fields sit at fixed places: the size at byte 0, the version at 4, the vendor at
   8, the device at 12, the 16-byte UUID from 16 to 31. Copy each into a `CacheHeader` of your own with `std::memcpy`,
   rather than reading it through a pointer cast to `uint32_t*`: the bytes of a file need not sit where a `uint32_t`
   may be read, and copying bytes is always allowed. The specification writes the fields "with the least significant
   byte first, regardless of host byte-order", which is how every machine the course runs on stores a `uint32_t`, so the
   copy reads them as they are.
3. **Compared in the header's own order.** Size, then version, then vendor, device and UUID, stopping at the first that
   differs. Size and version come first because they say how to read the rest: under another header version the later
   fields may mean something else, so a blob in another [[layout]] is called that, not "another GPU". The vendor comes
   before the device because another manufacturer's card is always another model too, and "another vendor" is the more
   useful thing to tell. The figure is that order.
4. **All of the UUID.** The UUID is the field that changes with the driver (Step 3: on this GPU it is the start of the
   driver package's version), and a driver may change any of its 16 bytes. `std::memcmp` compares all 16 in one call:
   it gives 0 when they are the same.
5. **Only a judge.** `InspectCache` says what it found and nothing more: no Vulkan call, no log line. What to do about
   the verdict is `FromFile`'s choice (Step 12). That is also why the tests can try it with made-up headers and no GPU,
   and why it can be `noexcept`, as the header declares it.

@figure inspect_flow

@plan
1. If the blob holds fewer than `32u` bytes, return `CacheVerdict::TooSmall`.
2. Make a `CacheHeader` of your own (it starts zeroed) and copy the five fields out of the blob with `std::memcpy`: the
   header size from byte `0u`, the version from byte `4u`, the vendor from byte `8u` and the device from byte `12u`,
   4 bytes each, then the 16 bytes of the UUID from byte `16u`.
3. Compare them with the device's header, in this order, and return at the first that differs: the header size
   (`CacheVerdict::BadHeaderSize`), the version (`CacheVerdict::BadVersion`), the vendor (`CacheVerdict::WrongVendor`),
   the device (`CacheVerdict::WrongDevice`), and all 16 bytes of the UUID with `std::memcmp`
   (`CacheVerdict::WrongUuid`).
4. If nothing differs, return `CacheVerdict::Usable`.

@rules
fewer than 32 bytes is `TooSmall`, checked before any byte is read; exactly 32 bytes is `Usable` | the header is 32 bytes, and a file cut short must not be read past its end. The test tries 0, 8 and 31 bytes; another test gives exactly 32, a header with no driver data after it, which is what an empty cache saves. A limit of 8 bytes, and a limit that also refuses exactly 32, are each caught (renders/mutations.out).
the [[layout]]: size at byte 0, version at 4, vendor at 8, device at 12, then the 16-byte UUID at 16; each 4-byte field a `uint32_t`, least significant byte first | the specification's `VkPipelineCacheHeaderVersionOne` (Step 3's figure); the tests build their blobs that way. The vendor and the device read from each other's place is caught (renders/mutations.out).
each field is compared with `device`'s, in the header's order: size `BadHeaderSize`, version `BadVersion`, vendor `WrongVendor`, device `WrongDevice`, UUID `WrongUuid`; nothing different is `Usable` | size and version say how to read the rest, so they come first. A test sets the size, the version, the vendor and the UUID wrong and expects `BadHeaderSize`, then puts the size right and expects `BadVersion`. The size not checked, and the vendor compared before the version, are each caught (renders/mutations.out).
vendor before device | so that another manufacturer's card is named as that, not as another model: the test changes both and expects `WrongVendor`. The device compared first is caught (renders/mutations.out).
all 16 bytes of the UUID are compared | a driver may change any of them; the test changes the first, the eighth and the last in turn. Comparing only 8, or none, is caught (renders/mutations.out).

@checks

@hint
`blob.data()` is a `const std::byte*`, so `blob.data() + 8u` is the vendor's first byte, and `std::memcpy(&field,
that, 4u)` copies a field out. `std::memcmp(a, b, 16u)` compares the two UUIDs and is 0 when they are the same. A
`CacheHeader` made with `CacheHeader saved;` starts zeroed (the header gives every field a default).

@pseudo
if blob has fewer than 32 bytes: return TooSmall
saved = a CacheHeader, copied out of the blob:
    bytes 0..3 headerSize, 4..7 headerVersion, 8..11 vendorId,
    12..15 deviceId, 16..31 uuid
if saved.headerSize    != device.headerSize:    return BadHeaderSize
if saved.headerVersion != device.headerVersion: return BadVersion
if saved.vendorId      != device.vendorId:      return WrongVendor
if saved.deviceId      != device.deviceId:      return WrongDevice
if the 16 uuid bytes differ (memcmp != 0):      return WrongUuid
return Usable

@mine

@seen Seven: every verdict, and the size checks at 0, 8, 31 and exactly 32 bytes.

## Step 10 · Create, and what it is made from {think} `VkPipelineCacheCreateInfo MakePipelineCacheCreateInfo(std::span<const std::byte> initialData, VkPipelineCacheCreateFlags flags = 0u) noexcept;   static Core::Result<PipelineCache> Create(const Devices::Device& device, VkPipelineCacheCreateFlags flags = 0u);   VkPipelineCache Handle() const noexcept;`

@job
Three functions and a deleter, all in `Pipeline.cpp`. `MakePipelineCacheCreateInfo` turns a blob and the flags into
the `VkPipelineCacheCreateInfo` that `vkCreatePipelineCache` reads. `PipelineCache::Create` makes an empty cache with
those flags, ready to build pipelines through; it fails only when Vulkan does, and then logs the error once and
returns it. `Handle` gives the `VkPipelineCache`. `CacheDeleter::operator()`, the function `UniqueHandle` calls,
destroys the cache when its owner goes.

@idea
1. **One create info for both ways in.** An empty cache is a create info with no initial data: the specification says
   "If initialDataSize is zero, the pipeline cache will initially be empty". So `MakePipelineCacheCreateInfo` takes a
   span of bytes and the flags, `Create` gives it an empty span, and Step 12 gives it a file's bytes. An empty span has
   a size of 0 and a null `data()`, which is exactly "no initial data".
2. **It points; it does not copy.** The create info holds the span's own pointer, so the bytes must live until
   `vkCreatePipelineCache` has read them, as the header says ("keep it alive"). In `FromFile` they do: they are a local
   of the same function.
3. **The flags go through.** `Create`'s flags reach the create info as they are. The default, 0, is right on every
   device; `EXTERNALLY_SYNCHRONIZED` needs a feature FRG's devices do not ask for (Step 7). The test uses exactly that:
   on such a device, flags that reach Vulkan give one validation error, and flags that are lost give none.
4. **Owned like every object FRG makes.** `vkCreatePipelineCache` gives the handle. It goes into the cache's
   `UniqueHandle` ([Lesson 01](lesson:1)), which calls its deleter once, when it holds a handle and is destroyed, and
   which moves the handle and empties its source, so `PipelineCache`'s moves are the header's `= default`. The deleter
   is a `CacheDeleter` that knows the device. The device's handle is kept a second time, in `device_`, because
   `SaveToFile` (Step 11) needs it and the deleter's copy is private to `UniqueHandle`. `PipelineCache`'s constructor
   is private, but `Create` is a member, so it may make one.
5. **A failure, logged where it happens.** When `vkCreatePipelineCache` fails, `Create` is the one place that knows what
   was being made, so it logs the error and returns it: FRG's rule, from [Lesson 10](lesson:10#step-6), Step 6, that an
   error is logged once, where it is found. Its log line needs `LogCategory()`, which the file gets from
   `FRG_LOG_CATEGORY_FILE` ([Lesson 05](lesson:5#step-5), Step 5); Lesson 21 gave `Pipeline.cpp` none, because its
   functions there log nothing. `PipelineCache` declares no category of its own, so its functions find the file's.
6. **A deleter that only destroys what is there.** `CacheDeleter::operator()` calls `vkDestroyPipelineCache` with its
   device and the handle, and only when it has both: a default-made deleter has no device, and Vulkan needs a valid one.

@figure create_flow

@plan
1. At the top of `Pipeline.cpp`, beside what Lesson 21 put there: include `Devices/Device.hpp` and `Core/Log.hpp`, and
   add a using line for `FRG::Devices` next to the one for `FRG::Core` (`Create` takes a `Device`). Inside
   `FRG::Pipelines`, above the first function, give the file its log category with `FRG_LOG_CATEGORY_FILE`, named
   `Pipeline`, if it has none yet.
2. `MakePipelineCacheCreateInfo`: make a value-initialised `VkPipelineCacheCreateInfo` with the sType
   `VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO`. Set its flags to the flags given, its initial data size to the span's
   size and its initial data pointer to the span's data. Return it.
3. `CacheDeleter::operator()`: if both the handle and the deleter's device (its `owner`) are set, destroy the cache
   with `vkDestroyPipelineCache`.
4. `Handle()`: return the handle the cache's `UniqueHandle` holds.
5. `Create`: make the create info from an empty span and the flags given, and call `vkCreatePipelineCache` with the
   device's handle.
6. If the result is negative, make an `Error` with `ErrorCode::VulkanCallFailed`, the name `"vkCreatePipelineCache"`
   and the result; log it with `LogError()` in the file's category, and return it.
7. Otherwise make a `PipelineCache`, put the handle into its `UniqueHandle` with a `CacheDeleter` holding the device's
   handle, store the device's handle in `device_` too, and return the cache.

@rules
the create info has the sType, the flags given, `initialDataSize` the span's size and `pInitialData` the span's own data pointer; `pNext` is null | the test checks all four for a 48-byte blob (the pointer must be the blob's own: the create info copies nothing), and for an empty span a size of 0, a null pointer and flags 0. `pNext` must be null (VUID-VkPipelineCacheCreateInfo-pNext-pNext): a value-initialised structure has it so. The flags dropped, and a size of 0, are each caught (renders/mutations.out).
`Create` passes its flags on to the create info | the test creates a cache with `EXTERNALLY_SYNCHRONIZED` on a device without `pipelineCreationCacheControl` (Step 7), and expects exactly one validation error, and that it names 02892 (VUID-VkPipelineCacheCreateInfo-pipelineCreationCacheControl-02892); flags that never reach Vulkan give none. `Create` giving 0 instead is caught (renders/mutations.out).
a failed `vkCreatePipelineCache` (a negative result) is `Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineCache", result)`, logged once with `LogError()`, and returned | the failure is Vulkan's, and `Create` is the one place that knows what was being made ([Lesson 10](lesson:10#step-6), Step 6). One test does make the call fail: in the tests, whose messenger returns `VK_TRUE` so that the layer skips every call it reports, `EXTERNALLY_SYNCHRONIZED` on a device without the feature returns `VK_ERROR_VALIDATION_FAILED` under the layer (1.4.357); with FRG's own messenger the call goes on and the course's GPU makes the cache (Step 7). That test counts validation errors, not Error records, so without the log line every test passes (renders/mutations.out), and this is checked only by reading it.
the handle goes into the cache's `UniqueHandle` with `CacheDeleter{device.Handle()}`, and `Handle()` returns it | the test needs a handle that is not null, asks Vulkan for the new cache's data through it (an empty cache holds at least its 32-byte header), and moves the cache and expects the new owner to hold a handle. A `Handle()` that returns null is caught (renders/mutations.out).
the device's handle is kept in `device_` as well | the header: `SaveToFile` needs it, and the deleter's copy is private to `UniqueHandle`. Left unset, the identity test of Step 11 crashes (renders/mutations.out).
the deleter calls `vkDestroyPipelineCache`, and only when it has both a device and a handle | a cache never destroyed is still alive when the device is destroyed, and the layer (1.4.357) reports it, naming the `VkPipelineCache`: `vkDestroyDevice(): VkDevice 0x559ece401570 has 1 leaked objects that have not been destroyed.` (the VkDevice's handle differs from run to run; VUID-vkDestroyDevice-device-05137). The `Create` test expects only the one error it asked for and finds `got: 2 == 1`; five of the six other GPU tests fail on the same report; the seventh, SetCache's, counts no validation errors and passes (renders/deleter.out, that mutation run alone with its whole output kept). The guard: `vkDestroyPipelineCache` needs a valid device (VUID-vkDestroyPipelineCache-device-parameter); a null handle would be allowed (VUID-vkDestroyPipelineCache-pipelineCache-parameter), but then there is nothing to destroy. `UniqueHandle` calls its deleter only when it holds a handle (`UniqueHandle.hpp`), and every deleter here is made with a device, so no test reaches the guard: without it every test passes (renders/mutations.out), and it is checked only by reading it.

@checks Part of the `Create` test runs only with the validation layer: without it there is no error to count, and the test checks the rest. With the layer, that part expects the one validation error, 02892 (Step 7); the test keeps that error out of the console, so What you see now shows only the test passing.

@hint
`vkCreatePipelineCache(device.Handle(), &info, nullptr, &handle)`. `PipelineCache`'s constructor is private, but
`Create` is a member, so `PipelineCache out;` works there, and so do `out.cache_` and `out.device_`. A new
`UniqueHandle<VkPipelineCache, CacheDeleter>(handle, CacheDeleter{device.Handle()})` is assigned to `out.cache_`. For
the log line: `LogError() << LogCategory() << error << End();` (Lessons 05 and 10).

@pseudo
MakePipelineCacheCreateInfo(initialData, flags):
    info = zeroed, sType = PIPELINE_CACHE_CREATE_INFO, flags
    initialDataSize = initialData.size()     (0 for an empty span)
    pInitialData    = initialData.data()     (null for an empty span)
    return info

CacheDeleter(handle): if handle and owner: vkDestroyPipelineCache(owner,
                      handle)
Handle: the UniqueHandle's handle

Create(device, flags):
    info = MakePipelineCacheCreateInfo(empty span, flags)
    result = vkCreatePipelineCache(device, info) into handle
    if result < 0:
        error = Error(VulkanCallFailed, "vkCreatePipelineCache", result)
        log it with LogError(); return it
    out = a PipelineCache
    out.cache_  = handle, with CacheDeleter{device's handle}
    out.device_ = device's handle
    return out

@mine

@seen Nine: the create info, and a cache made, holding its 32-byte header, moved and destroyed; `Create`'s flags reach
Vulkan (`EXTERNALLY_SYNCHRONIZED` gives the one validation error, 02892), and there is no other.

## Step 11 · Save {quick} `Core::Result<void> SaveToFile(const std::filesystem::path& path) const;`

@job
`SaveToFile` writes the cache's bytes, as the driver gives them, to the file at `path`, replacing what was there. On
success it logs one Info line naming the file in full and its size. When it cannot (Vulkan fails to give the bytes, or
the file cannot be opened or written) it logs one Error and returns it. This is the one function of the lesson that
can fail because of a file (Step 5).

@idea
1. **Ask twice.** Vulkan gives a cache's bytes the way it gives every answer of unknown size: `vkGetPipelineCacheData`
   with a null pointer says how many bytes there are; you make room for that many; the same call with the buffer fills
   it. The second call also writes back how many bytes it wrote, and that is the number that goes to the file.
2. **A cache that grew is still good.** If another thread built through the cache between the two calls, the cache grew,
   and the second call returns `VK_INCOMPLETE`. That is a success (positive), not an error: the specification says "Any
   data written to pData is valid and can be provided as the pInitialData member" of a later create info. So only a
   negative result is a failure.
3. **The bytes, unchanged.** The file is opened as a binary stream, because the bytes are not text: on Windows a text
   stream writes each byte 10 as two bytes, 13 and 10, and everything after it would move.
4. **One way out for every failure.** Three things can fail: either call, or the file (it did not open, or the write
   failed). Each becomes an `Error`, logged once, here, the only place that knows which step failed and the full path,
   and then returned. A small lambda that logs an error and returns it keeps each failure to one line. The figure is
   that path.
5. **Say where.** Success logs one Info line with the full path: `std::filesystem::absolute` of the path given (a
   relative path in a log does not say which folder the program ran in), written with `generic_string`, which uses `/`
   on every system.

@figure save_flow

@plan
1. Work out the full path: `std::filesystem::absolute` of the path given, as a generic string.
2. Call `vkGetPipelineCacheData` with the device in `device_`, the cache's handle, a size of `0u` to be filled in, and a
   null data pointer. If the result is negative, return an `Error` with `ErrorCode::VulkanCallFailed`, the name
   `"vkGetPipelineCacheData"` and the result.
3. Make a buffer of that many chars, and call `vkGetPipelineCacheData` again with it; the size is written back. A
   negative result is the same error.
4. Open the file at the path as an output stream with `std::ios::binary`, and write the buffer's bytes, as many as the
   second call said. If the file did not open or the write failed, return an `Error` with `ErrorCode::FileNotFound`
   and the text `"could not write the pipeline cache to "` followed by the full path.
5. Log every error of steps 2 to 4 once, with `LogError()` in the file's category, before returning it.
6. On success, log at Info `"Pipeline cache saved: "`, the full path, and the size in brackets with the word bytes
   (Step 5 shows such a line), then return success.

@rules
the bytes come from `vkGetPipelineCacheData` called twice, the second time with a buffer as large as the first said; the size it writes back is what goes to the file | as every Vulkan query of unknown size works. The test reads the saved file back and checks that its header is this device's: the first 32 bytes are the header Vulkan itself wrote. A save of the first 16 bytes only is caught (renders/mutations.out).
only a negative result from either call is a failure, `Error(ErrorCode::VulkanCallFailed, "vkGetPipelineCacheData", result)`; `VK_INCOMPLETE` is a success | the specification: `VK_INCOMPLETE` says the cache grew between the calls, and "Any data written to pData is valid and can be provided as the pInitialData member". No test can make either call fail, or the cache grow between them: treating `VK_INCOMPLETE` as a failure passes every test (renders/mutations.out), so this is checked only by reading it.
the file is opened with `std::ios::binary` | on Windows a text stream writes each byte 10 as two bytes, 13 and 10: the file would no longer hold the bytes the driver gave. This is the Windows C runtime's text mode (the C++ standard leaves it to the platform), not measured here: on Linux the two modes write the same bytes, so a text stream passes every test (renders/mutations.out), and this is checked only by reading it.
a file that did not open, or a write that failed, is `Error(ErrorCode::FileNotFound, "could not write the pipeline cache to " + the full path)` | `FileNotFound` is the nearest code FRG has: "A shader or cache file could not be opened" (`Result.hpp`); a write that fails after the file opened gets it too. The test saves into a folder that does not exist, and checks the code and that the error's text names the folder. The write not checked, and another code, are each caught (renders/mutations.out).
every failure is logged once, with `LogError()`, here | the header ("A failure ... once"): this is the only place that knows which step failed, and the full path. The test counts the Error records of the failed save: exactly one. Logged twice is caught (renders/mutations.out).
the full path is `std::filesystem::absolute(path).generic_string()` | the header's `<full path>`. The test saves to an absolute path, so the path written as given passes every test (renders/mutations.out): here it is checked only by reading it (Step 12's Warning, which a test checks, uses the same full path).
success logs, at Info, `Pipeline cache saved: FULLPATH (N bytes)`, N the size written | the header's What to log. The test looks for an Info record that starts with `"Pipeline cache saved: "`, its space included, and has `" bytes)"` in it. Another wording is caught (renders/mutations.out).

@checks

@hint
`vkGetPipelineCacheData(device_, cache_.Get(), &size, nullptr)` asks for the size, a `size_t`. A `std::vector<char>`
of that size takes the bytes, because `std::ofstream::write` takes a `const char*` and a `std::streamsize`, which is
signed: `static_cast<std::streamsize>(size)`. A lambda that logs an `Error` and returns it keeps the three failures to
one line each. `write` returns the stream, which tests false when the write failed.

@pseudo
full = absolute(path), as a generic string
fail(error): log error with LogError(); return error

size = 0
result = vkGetPipelineCacheData(device_, cache, &size, null)
if result < 0:
    return fail(Error(VulkanCallFailed, "vkGetPipelineCacheData",
                      result))
bytes = size chars
result = vkGetPipelineCacheData(device_, cache, &size, bytes)
if result < 0: return fail(the same Error)
out = the file at path, opened binary for writing
if it did not open, or writing size bytes failed:
    return fail(Error(FileNotFound,
                      "could not write the pipeline cache to " + full))
log Info: "Pipeline cache saved: " full " (" size " bytes)"
return success

@mine

@seen Eleven: a saved file whose header is this device's, with its Info line; and a save into a folder that does not
exist, which fails with one Error naming the file.

## Step 12 · Load {think} `[[nodiscard]] static Core::Result<PipelineCache> FromFile(const Devices::Device& device, const std::filesystem::path& path);`

@job
`FromFile` makes a cache from a file that `SaveToFile` wrote, on this run or an earlier one. When the file is this
device's, the new cache starts with its bytes, and an Info line says so. When the file is missing, will not open, is
not this device's, or the driver refuses it, the program still gets a working cache, an empty one, and a Warning that
says why (Step 5). The only error it returns is `Create`'s own. Two [[helpers]] go in an unnamed namespace above it:
`HeaderOf`, the header this device writes, and `WhyNot`, a verdict's reason in words.

@idea
1. **Every problem costs only time.** A missing, foreign or damaged file only makes this run start empty, once (Step 5).
   So every problem ends the same way: a Warning that says why, then `Create(device)` (Step 10), which gives an empty
   cache, or Vulkan's own error. That error is the only one `FromFile` returns. What differs is only the reason, and
   it is worth getting right, because each reason tells the reader something different to do. The figure is the
   order of the three questions below.
2. **Can the file be opened?** Open it as a binary stream: on Windows a text stream would turn each 13 10 back into 10,
   and the blob would come out shorter than it was saved. If it does not open, there are two cases worth telling
   apart: it is not there ("does not exist yet": a first run, nothing to do), or it is there and will not open ("could
   not be read": worth a look). `std::filesystem::exists`, in its form that takes a `std::error_code`, says which
   without throwing.
3. **Is it this device's?** Read every byte, then judge them with `InspectCache` (Step 9: `Usable`, or the first
   reason not) against `HeaderOf(device)`: the header this device writes, made of the size 32, the version
   `VK_PIPELINE_CACHE_HEADER_VERSION_ONE`, and the vendor, device and UUID from the device's `Properties()` (its GPU's
   `VkPhysicalDeviceProperties`, [Lesson 10](lesson:10#step-28), Step 28). It must match what `SaveToFile` wrote, or
   the file just saved would be refused. Only bytes that pass reach Vulkan: Vulkan allows only bytes that came from
   `vkGetPipelineCacheData`, and nothing else checks that (Step 4).
4. **Why not, in words.** A verdict that is not `Usable` becomes one short reason by `WhyNot`: "was saved by another
   driver version" (`WrongUuid`: nothing to do after a driver update), "was saved on another GPU" (`WrongVendor`,
   `WrongDevice`), or "is not a [[pipeline]] cache this driver can read" (`TooSmall`, `BadHeaderSize`, `BadVersion`: look
   at the file).
5. **Does the driver take it?** The bytes go to `vkCreatePipelineCache` through `MakePipelineCacheCreateInfo`
   (Step 10), which points into them: they are a local of this function, so they live long enough. A driver that
   refuses them also only costs time: a Warning, "was refused by the driver", then `Create(device)`.
6. **Made as `Create` makes one.** The handle with its deleter, and `device_` set, since `SaveToFile` needs it on a
   loaded cache as on a new one. Then one Info line, with the full path and the number of bytes read.

@figure fromfile_flow

@plan
1. Above `FromFile`, in an unnamed namespace, write `HeaderOf`: a `CacheHeader` with the header size `32u`, the version
   `VK_PIPELINE_CACHE_HEADER_VERSION_ONE`, and the vendor, the device and the 16 UUID bytes from the device's
   `Properties()` (its `vendorID`, `deviceID` and `pipelineCacheUUID`).
2. Beside it, `WhyNot`: for `CacheVerdict::WrongUuid` return `"was saved by another driver version"`; for
   `CacheVerdict::WrongVendor` and `CacheVerdict::WrongDevice`, `"was saved on another GPU"`; for any other,
   `"is not a pipeline cache this driver can read"`.
3. In `FromFile`, work out the full path as `SaveToFile` does. Each Warning below is `"Pipeline cache "`, the full
   path, a space, the reason, then `": starting empty"`, logged with `LogWarning()` in the file's category; after each
   one, return what `Create` gives for the device.
4. Open the file as an input stream with `std::ios::binary`. If it did not open, the reason is `"could not be read"`
   when `std::filesystem::exists` (its form with an error code) says the path is there, and `"does not exist yet"`
   when not: warn, and return `Create`'s cache.
5. Read every byte of the file into a buffer of chars, and [[view]] it as a span of `std::byte` with `std::as_bytes`.
6. Judge the span with `InspectCache` against `HeaderOf` the device. If the verdict is not `CacheVerdict::Usable`, warn
   with `WhyNot` of the verdict, and return `Create`'s cache.
7. Make the create info with `MakePipelineCacheCreateInfo` from the span, and call `vkCreatePipelineCache`. If the
   result is negative, warn with `"was refused by the driver"`, and return `Create`'s cache.
8. Otherwise make the `PipelineCache` as `Create` does (the handle with its `CacheDeleter`, and `device_`). Log at Info
   `"Pipeline cache loaded: "`, the full path, and the number of bytes read, as Step 11's line gives its size; return
   the cache.

@rules
`HeaderOf(device)` is size `32u`, version `VK_PIPELINE_CACHE_HEADER_VERSION_ONE`, `vendorID` and `deviceID` from `device.Properties()`, and its 16-byte `pipelineCacheUUID` | the header: a blob is judged "against this device's own header (Device::Properties: vendorID, deviceID, pipelineCacheUUID)". Loading the file just saved must give no Warning, so `HeaderOf` must match what `SaveToFile` wrote; the vendor left out is caught (renders/mutations.out).
every problem is a Warning, then `return Create(device)`: never an error of its own | the header: "a stale or damaged cache is a performance loss, never a reason to refuse to start". The test loads a missing file and a file of 100 x's, expects a cache from each, at least two Warnings between them, and no record at Error or above (the next test checks each file's own Warning). A missing file, and a rejected file, each made an error, are caught (renders/mutations.out).
each Warning reads `Pipeline cache FULLPATH WHY: starting empty`, FULLPATH being `std::filesystem::absolute(path).generic_string()` | the header's What to log. The test looks for each reason followed by `: starting empty`, and loads one file by a relative name to check that the Warning names it in full: a relative path in a log does not say which folder the program ran in. The path as given is caught (renders/mutations.out).
a file that does not open: WHY is `does not exist yet` when it is not there, `could not be read` when it is | the header. The test checks the first. The second is checked only by reading it: on the course's machine the tests run as root, who can open every file, so a copy that always says "does not exist yet" passes every test (renders/mutations.out). Run as another user, a file with no read permission gives "could not be read": checked here not with the tests but with a copy of those two lines, run as root and as the user nobody on a file of mode 0 (renders/perm47.cpp; the run is renders/perm47.out, where root gets `locked: opened` and nobody `locked: could not be read`).
the file is read whole, with `std::ios::binary` | a text stream on Windows would turn 13 10 back into 10, and the blob would come out shorter than it was saved (the Windows C runtime's text mode, not measured here). On Linux the two modes read the same bytes, so a text stream passes every test (renders/mutations.out): this is checked only by reading it.
the bytes are judged with `InspectCache(blob, HeaderOf(device))` before Vulkan sees them | the header's What must hold: Vulkan's rules allow only bytes that came from `vkGetPipelineCacheData` (VUID-VkPipelineCacheCreateInfo-initialDataSize-00769), and nothing checks that; and only this check can say why a file was not used. Without the check, the foreign files and the file of x's go to Vulkan and no Warning gives a reason, which is caught (renders/mutations.out).
a verdict that is not `Usable` gives WHY by `WhyNot`: `WrongUuid` is `was saved by another driver version`; `WrongVendor` and `WrongDevice` `was saved on another GPU`; `TooSmall`, `BadHeaderSize` and `BadVersion` `is not a pipeline cache this driver can read` | the header's What to log; each says what to do: nothing after a driver update or on another GPU, and look at the file when it is not a cache at all. The test writes five files, the UUID's last byte changed, the vendor, the device, cut to 16 bytes, and 100 x's, which are `WrongUuid`, `WrongVendor`, `WrongDevice`, `TooSmall` and `BadHeaderSize` (the letter x is the byte 0x78, so the size field reads 0x78787878, not 32: renders/make.out line 22 gives `BadHeaderSize`), and checks each Warning's words. `WrongDevice` called not a cache, `TooSmall` called another driver, and one message for all are each caught (renders/mutations.out). None of the files has another header version, so `BadVersion`'s words are checked only by reading it.
a usable blob is handed to Vulkan, through `MakePipelineCacheCreateInfo(blob)` | the header's What must hold: a cache made from it holds what the driver kept last time. This is checked only by reading it: on the course's GPU a cache made from the file and an empty one hold the same 32 bytes, so a copy that hands Vulkan an empty span instead passes every test (renders/mutations.out).
a negative result from that `vkCreatePipelineCache` is the Warning with WHY `was refused by the driver`, then `Create(device)` | the header's What to log: the bytes were this device's and the driver still would not take them, which also only costs time. Vulkan accepted even 100 x's here (Step 4), so no test reaches this: refused bytes made an error pass every test (renders/mutations.out), and it is checked only by reading it.
a cache made from the file logs, at Info, `Pipeline cache loaded: FULLPATH (N bytes)`, N the number of bytes read | the header's What to log. The end-to-end test (Step 13) looks for an Info record that starts with `"Pipeline cache loaded: "`, its space included, and has the file's size in it, as `(32 bytes)` here. Another wording, and a wrong count, are each caught (renders/mutations.out).
the cache made from the file is built as `Create` builds one: the handle with its deleter, and `device_` | `SaveToFile` needs `device_` on a loaded cache as on a new one (the header: "SaveToFile needs it"). No test saves a loaded cache, so `device_` left unset there passes every test (renders/mutations.out): checked only by reading it.

@checks The Info line "[[Pipeline]] cache loaded" is checked by the end-to-end test, which builds a pipeline through the cache and so passes at Step 13.

@hint
`std::ifstream in(path, std::ios::binary)` tests false when the file did not open. `std::filesystem::exists(path, ec)`,
with a `std::error_code ec`, is the overload that does not throw. Read the whole file with two
`std::istreambuf_iterator<char>`, the first `(in)`, the second default-made, into a `std::vector<char>`; wrap the first
in an extra pair of parentheses, or the compiler reads the line as a function declaration (g++ says "parentheses were
disambiguated as a function declaration"; what MSVC says was not checked). `std::as_bytes(std::span(bytes))` turns it into the
`std::span<const std::byte>` that `InspectCache` takes. `WhyNot` is a `switch` that returns a `const char*`.

@pseudo
HeaderOf(device):                               (unnamed namespace)
    props = device.Properties()
    { size 32, VK_PIPELINE_CACHE_HEADER_VERSION_ONE, props.vendorID,
      props.deviceID, the 16 bytes of props.pipelineCacheUUID }
WhyNot(verdict):                                (unnamed namespace)
    WrongUuid               -> "was saved by another driver version"
    WrongVendor, WrongDevice -> "was saved on another GPU"
    anything else -> "is not a pipeline cache this driver can read"

FromFile(device, path):
    full = absolute(path), as a generic string
    (Warning(why) below is the line, at Warning:
     "Pipeline cache " full " " why ": starting empty")
    in = the file at path, opened binary
    if it did not open:
        why = "could not be read" if path exists,
              else "does not exist yet"
        Warning(why); return Create(device)
    bytes = every byte of in;  blob = bytes as std::byte
    verdict = InspectCache(blob, HeaderOf(device))
    if verdict is not Usable:
        Warning(WhyNot(verdict)); return Create(device)
    info = MakePipelineCacheCreateInfo(blob)
    if vkCreatePipelineCache(device, info) into handle < 0:
        Warning("was refused by the driver"); return Create(device)
    out = a PipelineCache: cache_ = handle with its deleter,
          device_ = device's handle
    log Info: "Pipeline cache loaded: " full " (" bytes.size() " bytes)"
    return out

@mine

@seen Thirteen: a missing file and a file of x's each only warn and give a cache, and each rejected file's Warning
says why.

## Step 13 · The builder's cache {quick} `GraphicsPipelineBuilder& SetCache(VkPipelineCache cache);   GraphicsPipelineBuilder& SetCache(const PipelineCache& cache);`

@job
Two setters, in `GraphicsPipelineBuilder.cpp`, that say which cache the builder's pipelines are built through: a
`VkPipelineCache` handle, or FRG's own `PipelineCache`. Each returns the builder, so calls chain. Nothing else
changes: Lesson 21's `Build` already reads the cache from the description.

@idea
1. **`Build` already reads it.** Lesson 21's `Build` hands the description's `cache` to `vkCreateGraphicsPipelines`;
   until now it was always `VK_NULL_HANDLE`, no cache. So setting a cache is storing one handle in the description, and
   returning the builder so that calls chain.
2. **One setter does the work.** The form that takes FRG's `PipelineCache` has nothing of its own to do: it passes the
   cache's `Handle()` (Step 10) to the other. A `VkPipelineCache` a program made some other way goes straight to the
   first.
3. **The handle, not the cache.** The description holds a `VkPipelineCache`, not the `PipelineCache` that owns it: the
   program keeps its `PipelineCache` alive for as long as it builds through it, and saves it at the end.

@plan
1. In `GraphicsPipelineBuilder.cpp`, the `SetCache` that takes a `VkPipelineCache`: store it in the description's
   `cache` field, and return the builder.
2. The `SetCache` that takes a `PipelineCache`: call the other `SetCache` with the cache's `Handle()`, and return what
   it returns.

@rules
`SetCache(VkPipelineCache)` stores the handle in `desc_.cache` and returns `*this` | the test sets a made-up handle and reads it back with `Desc().cache`; a builder never given one keeps `VK_NULL_HANDLE`. The end-to-end test chains it into `Build`. A setter that stores nothing is caught (renders/mutations.out).
`SetCache(const PipelineCache&)` passes its cache's `Handle()` on to the other `SetCache` | the test checks that the description then holds the cache's `Handle()`. A setter that ignores the cache is caught (renders/mutations.out).

@checks

@hint
`desc_` is the builder's `GraphicsPipelineDesc` (Lesson 21), and `cache` is one of its fields. The second setter can
`return` the first one's result.

@pseudo
SetCache(handle):  desc_.cache = handle; return *this
SetCache(cache):   return SetCache(cache.Handle())

@mine

@seen All fifteen: the description holds the cache, and a pipeline built through a cache that was saved, loaded and
built through again.

# Run the tests

## Step 14 · Run the tests {quick}

```
cd frg
REM this lesson (Linux: ./TestEngine.sh 47)
TestEngine.bat 47
REM this lesson and every one before it
TestEngine.bat 47 upto
```

@tests
A blob from this device is usable | every field compared
A blob too short to hold a header is rejected | the size first
A blob from another vendor is rejected | vendor before device
A blob from a different model of the same vendor is rejected | the device
A blob from an older driver on the same device is rejected | all 16 bytes of the UUID
A bad header size or version is named before vendor, device or UUID | the header's order
A blob of exactly the header size and nothing else is usable | 32 bytes is enough
MakePipelineCacheCreateInfo points at the blob and keeps the flags | the create info
Create makes an empty cache, which holds its header | `Create` and its flags, `Handle`, the deleter
A saved cache carries this device's identity | `SaveToFile`'s two calls, and its Info line
A cache that cannot be written is an error, logged once | the write checked
A missing or foreign cache file only warns, and starts empty | `FromFile` never fails because of the file
A rejected cache file's warning says why | one sentence a verdict
SetCache records the cache a pipeline is built through | both `SetCache`
A cache is saved, loaded, and used again | all of it, end to end, but the bytes reaching Vulkan

**Done when** all 15 pass, and `TestEngine.bat 47 upto` passes too. Seven need a GPU; on a machine without one they
are skipped, and say so.

@box At work
A pipeline cache is an optimisation that must never change what a program does: the same pipelines are built, with or
without it, and a test can only check what is around it, as this lesson's do. Whether it saves time is a question for
each GPU and driver, answered by timing a cold start and a warm one on that machine, with the driver's own disk cache
in mind (Step 6). A program can build its pipelines at start-up or on a loading screen, so that a missing or foreign
cache costs time there and not in the middle of play.
@end

# Going deeper

@details Merging caches, and a cache per thread
`vkMergePipelineCaches` adds the contents of other caches into one. A program can give each thread that builds
pipelines its own cache, created with `EXTERNALLY_SYNCHRONIZED` on a device with the feature (Step 7), and merge them
into one before saving. FRG does not do this: its `PipelineCache` is one cache that any thread may build
through, which the specification allows. Neither way was timed here: on the course's GPU there is nothing in the caches
to merge.
@end

# Where this shows up next

- [Lesson 55](lesson:55) writes the compute builder's two `SetCache`, the same as this lesson's.
