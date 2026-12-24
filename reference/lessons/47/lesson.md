lesson: 47
title: Pipeline caching
emoji: 🗃️
kind: Engine
time: about two hours: ten minutes of warm-up, thirty of reading with measurements, then five build steps. Step 10 is a good place to stop.
shape: 4

# Warm-up

One fixit from Lesson 46, about ten minutes. A colleague's fade is too dark in the middle and wrong at its ends: before
you open a hint, say whether the number the shader writes is a stored number or an amount of light.

@fixit 46a

# Before you start

@outcome
A pipeline cache, saved to a file at the end of one run of a program and loaded at the start of the next. So a driver
that keeps its compiled pipelines can skip that work. Your FRG gains `InspectCache`, which judges a cache file before
it is used, `PipelineCache` (create, save, load) and the builder's two `SetCache`: nine functions, and 15 tests, 7 of
which need your GPU.

**Time:** about two hours. Ten minutes of warm-up, thirty of reading with measurements, then five build steps. Step 10
is a good place to stop.

@figure route

@labels

# Part 1 · The problem

## Step 1 · What a pipeline cache is for {background}

**What it is for.** A *pipeline* ([Lesson 21](lesson:21), Step 1) is the Vulkan object that holds a draw's shaders and
fixed settings. Building one is when the *driver*, the graphics card maker's software, turns the shaders' SPIR-V (the
binary form a shader is compiled to for Vulkan) into the GPU's own instructions
([Lesson 02, Step 6](lesson:2#step-6)). A program does that again for every pipeline at every start. A
{{pipeline cache|pipeline-cache|pipeline caches,VkPipelineCache|The driver's store of compiled pipeline code, a VkPipelineCache. Pipelines built through it may leave their code in it and later ones take it from there; saved with vkGetPipelineCacheData and loaded with vkCreatePipelineCache, it lasts from one run of a program to the next. What a driver keeps in it is the driver's choice: the course's GPU keeps nothing.}}
is a place for that work. A pipeline built through it may leave its compiled code there. A later one built through
the same cache may take it from there instead of compiling again. Saved to a file, it lasts until the next run.

**Where it sits.** Between two runs of one program:

@figure lifecycle

**One pipeline, by numbers.** Lesson 21's test pipeline took 0.8 ms to build on the course's GPU
([Lesson 21, Step 1](lesson:21#step-1)). That is the work a cache could keep. Step 2 measures whether it does here.

## Step 2 · Measured: nothing is faster here {background}

Twenty pipelines, from the same two shaders with four blend modes and five depth tests, built four ways, in three
rounds. The columns: no cache; through a new, empty cache; through that same cache again; through a cache made from
the bytes that cache saved after its second pass. Wall-clock milliseconds for all twenty, on the course's GPU, with the
course's reference code and validation layer 1.4.357, the checking layer between a program and the driver (Lesson 05).
`renders/make.out` holds the run; the program that made it needs the reference engine, which is not in your copy:

@terminal renders/make.out 6-11

No column is faster than the others beyond the spread between rounds. {os|The first number of all, the program's first
twenty pipelines, is the largest, and it comes before any cache is used.|The largest number, 12.9, is in the last column of round 1, and rounds 2 and 3 of that column do not repeat it.} The last line holds the reason: the saved
bytes are 32 every time, however many pipelines went through the cache. The course's GPU keeps nothing in a pipeline
cache, so on it a cache saves no time. What a hardware GPU's driver keeps, and what that saves, was not measured here.
This lesson measures and tests the file around the cache instead, what it says about the GPU that wrote it, and what a
program does when that GPU is not its own.

## Step 3 · The saved bytes and their header {background}

`vkGetPipelineCacheData` gives a cache's bytes: a
{{cache blob|cache-blob|cache blob,cache blobs|The bytes vkGetPipelineCacheData gives for a pipeline cache: a 32-byte header naming the GPU and driver that saved them (size, version, vendorID, deviceID, pipelineCacheUUID), then whatever the driver keeps, in its own format.}}.
It starts with a header that Vulkan defines, 32 bytes in five fields, then the driver's own data in a format only it
knows:

@figure header

Each 4-byte field is written "with the least significant byte first, regardless of host byte-order" (the
specification, 1.4.357): the vendor 0x10005 is the bytes 05 00 01 00. The last three fields are the GPU's own
`VkPhysicalDeviceProperties` (`vendorID`, `deviceID`, `pipelineCacheUUID`), as `Device::Properties()` gives them
([Lesson 10, Step 28](lesson:10#step-28)). The course's GPU, and the 32 bytes Step 2 saved, read as the header:

@terminal renders/make.out 1-5

@terminal renders/make.out 13-15

The UUID ("universally unique identifier") is the field that names the driver. Read as text, this one is
{os|`t-766909b321)aaa`: the last 13 characters of `(git-766909b321)`, the git commit named in the driver's own
description, its `driverInfo`, then the letter a three times. So a lavapipe built from another commit would have
another UUID, and every cache saved before would become foreign to it; no other build was run here.|`26.3.3-arch3.1aa`: the driver's version as its own description, its `driverInfo`, gives it, then the letter a twice.
So a lavapipe of another version would have another UUID, and every cache saved before would become foreign to it. The
Windows recording's lavapipe, an older version, has another one.} What a driver puts
in its UUID, and when it changes, is
the driver's choice.

## Step 4 · Bytes from somewhere else {background}

What does Vulkan do with bytes that do not fit the device? The specification (1.4.357): "If the pipeline cache data is
incompatible (as defined below) with the device, the pipeline cache will be initially empty." Measured with the saved
bytes' last UUID byte changed, standing in for another driver's bytes, and with 100 bytes of the letter x, each given
straight to `vkCreatePipelineCache` under validation layer 1.4.357. The layer reports to a *messenger*, the function it
calls with each report ([Lesson 10, Step 9](lesson:10#step-9)). This program's messenger returns `VK_TRUE`, as the
tests' does, so a call the layer reported would fail ([Lesson 10, Step 5](lesson:10#step-5), the Deeper box):

@terminal renders/make.out 24-27

@terminal renders/make.out 28-29

Both succeed, and the layer reports nothing. The first is allowed: a program may give another driver's bytes, and gets
an empty cache. The x's are not: Vulkan requires that the bytes "must have been retrieved from a previous call to
`vkGetPipelineCacheData`" (`VUID-VkPipelineCacheCreateInfo-initialDataSize-00769`), and a file of x's never was. So
FRG looks at the header first and hands Vulkan only bytes whose header is this device's. Its answer, a
{{cache verdict|cache-verdict|cache verdict,cache verdicts|What InspectCache says of a cache blob against the device that would load it: Usable, or why not (TooSmall, BadHeaderSize, BadVersion, WrongVendor, WrongDevice, WrongUuid).}},
also says why: Step 9's `InspectCache` gives it.

## Step 5 · Never a reason to stop {background}

A program's first run has no cache file. A driver update can make every old one foreign (Step 3). A crash while saving
can leave one cut short. None of these is a reason for a program not to start: each only costs, once, the time the
cache would have saved. So `PipelineCache::FromFile` never fails because of the file. It says what it found, as a
Warning, and starts with an empty cache; Step 12's trace shows each Warning.

Only `SaveToFile` can fail because of a file: a folder that does not exist, or one the program may not write to. That
is an error, logged once where it happens, so that whoever reads the log knows why the next run starts empty.

## Step 6 · The driver's own cache {background}

Mesa, the open-source [[family]] of drivers lavapipe belongs to, can keep compiled shaders in a folder of its own,
whatever the program does. Such a cache could hide what a pipeline cache saves. {os|On the course's GPU it hid nothing in
Step 2.|On Linux lavapipe does use that folder, as the box below shows, so Step 2's times may hold its help
too.} On another driver, time a cold start and a warm one with that driver's own cache in mind.

@details Deeper: Mesa's folder, measured
The variable `MESA_SHADER_CACHE_DIR` names that folder. Step 2's rounds, run again with the variable set to a new,
empty folder:

@terminal renders/make.out 44-49

{os|Lavapipe wrote nothing to that folder, and the times stay within Step 2's spread, 2.3 to 3.3 ms, so nothing hid a
pipeline cache there.|Here lavapipe wrote 15 files to that folder. The first twenty pipelines, built while it was empty, took 7.1 ms, and
every later twenty 3.0 to 5.4 ms, with a pipeline cache or without one. So a pipeline cache is not what made the later
ones faster.}
@end

## Step 7 · One thread at a time, or many {background}

A pipeline cache may be used by several threads at once: the specification (1.4.357) says its use "is internally
synchronized, and the same pipeline cache object can be used in multiple threads simultaneously". A program that uses
a cache from one thread at a time can say so with the flag `VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT`.
Then "the implementation may skip any unnecessary processing needed to support simultaneous modification from multiple
threads where allowed". The flag needs Vulkan 1.3's `pipelineCreationCacheControl`, a *feature*: an optional
capability a device must be asked for when it is made ([Lesson 06](lesson:6)). FRG's `DeviceBuilder` never asks for
this one. Under the tests' messenger (Step 4), first without the feature, then with it asked for by a
`VkPhysicalDeviceVulkan13Features` of your own given to `DeviceBuilder::AddExtensionStruct` (Lesson 06):

@terminal renders/make.out 30-35

FRG's `Create` takes the flag; its default, 0, needs no feature.

@details Deeper: the same flag under FRG's own messenger
The tests' messenger returns `VK_TRUE`, so the layer stops every call it reports: `vkCreatePipelineCache` returns
`VK_ERROR_VALIDATION_FAILED_EXT`, and no cache is made. FRG's own messenger returns `VK_FALSE`: the call goes on to the
driver. A small plain-Vulkan program, the flag on a device without the feature, once with a messenger of each kind:

@terminal renders/messenger47.out 1-5

With `VK_FALSE`, the course's GPU made the cache; what another driver does there was not measured.
@end

# Part 2 · Where the code goes

## Step 8 · The files {background}

| File | What goes in it | Steps |
|---|---|---|
| `frg/src/Pipelines/Pipeline.cpp` (yours, from Lesson 21) | `InspectCache`, `MakePipelineCacheCreateInfo`, and `PipelineCache`'s five: `Create`, `Handle`, its deleter, `SaveToFile`, `FromFile` | 9 to 12 |
| `frg/src/Pipelines/GraphicsPipelineBuilder.cpp` (yours, from Lesson 21) | the two `SetCache` | 13 |

Both files already open the module's namespace, `FRG::Pipelines`, and every function of this lesson goes inside it.
`Pipeline.hpp` declares all of it, with `CacheHeader`, `CacheVerdict` and `PipelineCache`. `CacheDeleter`, declared
inside `PipelineCache`, is the cache's deleter, as Lesson 21's `PipelineDeleter` is the pipeline's. Run
`TestEngine.bat 47` before writing anything. All 15 tests wait, for nine functions:

@terminal sim/step-0.txt 37-53

Eight of the tests need no GPU; seven need one, and none of them draws. From Step 10 on, the GPU traces run as those
tests do. `device` is a `Device` made with validation layer 1.4.357, under a messenger that returns `VK_TRUE`. Each
trace writes its files in the folder the program runs in, `<this folder>` in the comments.

# Part 3 · Build it

## Step 9 · The verdict {quick sim=9} `CacheVerdict InspectCache(std::span<const std::byte> blob, const CacheHeader& device) noexcept;`

`InspectCache` reads a blob's header and says whether this device can use it. `CacheHeader` holds Step 3's five fields
as numbers: `headerSize`, `headerVersion`, `vendorId`, `deviceId` and `uuid`. {os|On Step 3's 32 bytes:|On the 32 bytes that Windows' lavapipe saves, Step 3's but for the UUID:}

```
const uint8_t saved[32] = {0x20, 0, 0, 0,  0x01, 0, 0, 0,  0x05, 0, 0x01, 0,  0, 0, 0, 0,     // Step 3's header
                           't', '-', '7', '6', '6', '9', '0', '9', 'b', '3', '2', '1', ')', 'a', 'a', 'a'};
std::span<const std::byte> blob = std::as_bytes(std::span(saved));   // the same 32 bytes, as std::byte
CacheHeader here;                          // the header this GPU writes: every field 0 so far
here.headerSize = 32u;
here.headerVersion = 1u;
here.vendorId = 0x10005u;
here.deviceId = 0x0u;
std::memcpy(here.uuid, "t-766909b321)aaa", 16u);
CacheVerdict v1 = InspectCache(blob, here);              // Usable
CacheVerdict v2 = InspectCache(blob.first(31u), here);   // TooSmall: 31 bytes cannot hold the header
here.uuid[15] = 'b';                                     // a driver whose UUID ends in b
CacheVerdict v3 = InspectCache(blob, here);              // WrongUuid
```

**The contract.** Fewer than 32 bytes is `TooSmall`: such a blob holds no whole header. Otherwise the five fields
(Step 3) are compared with `device`'s in the header's order, and the first that differs names the verdict; none:
`Usable`.

The order is size, version, vendor, device, UUID. Size and version say how to read the rest. Another manufacturer's
card is always another model too, so "another vendor" is the more useful thing to say. Further cases,
the tests' own, each a variation of Step 3's blob:

| The blob | Verdict |
|---|---|
| 0 bytes, or 8 | `TooSmall` |
| 64 bytes: the header, then 32 more | `Usable` |
| vendor 0x20005 | `WrongVendor` |
| vendor 0x20005 and device 1 | `WrongVendor`: the vendor is named |
| device 1 | `WrongDevice` |
| byte 0, 7 or 15 of the UUID changed | `WrongUuid` |
| size 16, version 99, vendor and UUID changed | `BadHeaderSize`; with the size put back to 32, `BadVersion` |
| 100 bytes of the letter x (Step 4) | `BadHeaderSize`: the size field reads 0x78787878 |

@byhand
Q: A version that says `TooSmall` for 32 bytes or fewer. What is `v1`?
A: `TooSmall`: every cache the course's GPU saves (32 bytes, Step 2) is refused.
Q: A version that compares the device before the vendor. What does it say of the blob with vendor 0x20005 and device 1?
A: `WrongDevice`, where the test expects `WrongVendor`.
Q: A version that compares only the first 8 bytes of the UUID. What is `v3`?
A: `Usable`: the byte that changed is the 16th, and it is never looked at.
Q: A version that reads the vendor from byte 12 and the device from byte 8. What is `v1`?
A: `WrongVendor`: it reads the vendor as 0, and this GPU's is 0x10005.

**Also required.** Copy each field out of the blob with `std::memcpy`, not through a pointer cast to `uint32_t*`. The
bytes of a file need not sit where a `uint32_t` may be read, and copying bytes is always allowed. On x64 a version
with casts gives the same verdicts, even for a blob at an odd address, so this is checked only by reading it.
`noexcept` again on the definition.

**Write** `InspectCache` in `Pipeline.cpp`, after Lesson 21's functions.

@details Need a reminder? std::span, memcpy and memcmp
`blob.size()` is its number of bytes and `blob.data()` a pointer to the first; `blob.data() + 8` points at byte 8.
`std::memcpy(&x, p, 4u)` copies 4 bytes from `p` into `x`. `std::memcmp(a, b, n)` compares `n` bytes and gives 0 when
they are all equal. `blob.first(n)` is a span of its first `n` bytes. `CacheHeader` starts with every field 0.
@end

@nudge
What must you know about the blob before you read its byte 8?

@nudge
At which byte does each field start, by Step 3's figure?

@nudge
How many bytes does the UUID have, and how many of them can a driver change?

@mine

@seen Seven: every verdict, and the size checks at 0, 8, 31 and exactly 32 bytes.

## Step 10 · Create, and what it is made from {think sim=10} `VkPipelineCacheCreateInfo MakePipelineCacheCreateInfo(std::span<const std::byte> initialData, VkPipelineCacheCreateFlags flags = 0u) noexcept;   static Core::Result<PipelineCache> Create(const Devices::Device& device, VkPipelineCacheCreateFlags flags = 0u);   VkPipelineCache Handle() const noexcept;`

`vkCreatePipelineCache` makes a cache from a `VkPipelineCacheCreateInfo`: its flags, and the bytes to start from.
`MakePipelineCacheCreateInfo` fills one; `Create` makes an empty cache with it, and `Handle` gives the cache's
`VkPipelineCache`. Like every FRG object, the cache is held in a `UniqueHandle` ([Lesson 01](lesson:1)): it calls its
deleter, here `CacheDeleter::operator()`, once, when it is destroyed holding a handle, and a move leaves the source
empty. `std::move(cache).Value()` takes the cache out of its `Result` (Lesson 10).

```
const std::byte blob[48]{};
VkPipelineCacheCreateInfo info = MakePipelineCacheCreateInfo(blob, VK_PIPELINE_CACHE_CREATE_EXTERNALLY_SYNCHRONIZED_BIT);
                                 // sType PIPELINE_CACHE_CREATE_INFO, flags EXTERNALLY_SYNCHRONIZED,
                                 // initialDataSize 48, pInitialData blob itself: nothing is copied
VkPipelineCacheCreateInfo empty = MakePipelineCacheCreateInfo({});   // initialDataSize 0, pInitialData null, flags 0
{
    auto cache = PipelineCache::Create(device);              // a cache: cache->Handle() is not VK_NULL_HANDLE
    size_t bytes = 0;
    VkResult r = vkGetPipelineCacheData(device.Handle(), cache->Handle(), &bytes, nullptr);  // VK_SUCCESS, bytes 32
    PipelineCache moved = std::move(cache).Value();          // moved holds the handle
}   // moved, then the device, destroyed: the layer reports nothing
```

**The contract.** The create info points at the bytes given (an empty span: none, so the cache starts empty) and
carries the flags. `Create` makes an empty cache with its flags, owned by a `UniqueHandle` with a `CacheDeleter`.

"If initialDataSize is zero, the pipeline cache will initially be empty" (the specification, 1.4.357), and an empty
span has a size of 0 and a null `data()`. The create info holds the span's own pointer, so the bytes must live until
`vkCreatePipelineCache` has read them. One further case, the tests': `EXTERNALLY_SYNCHRONIZED` on this device, whose
feature is off (Step 7), under the tests' messenger. `Create` returns an error, `VulkanCallFailed` from
`vkCreatePipelineCache` with `VK_ERROR_VALIDATION_FAILED_EXT`; the layer reports 02892 once, and `Create` logs one
Error record.

@byhand
Q: A `MakePipelineCacheCreateInfo` that never sets the flags. What does `info.flags` hold, and what does the further case give?
A: 0. The further case then makes a cache, with no validation error: the test expects exactly one, 02892.
Q: A deleter that destroys nothing. What happens when the device is destroyed?
A: Layer 1.4.357 reports `VUID-vkDestroyDevice-device-05137`, a device destroyed while an object made from it is still alive, and names the `VkPipelineCache`. The `Create` test finds 2 validation errors where it expects 1 (renders/deleter.out).
Q: A `Create` that returns the failure without logging it. What does the further case show, and does a test notice?
A: No Error record in the Pipeline category. The test counts validation errors, not log records, so it passes (renders/mutations.out): checked only by reading it.

**Also required.**

- `Create`'s failure, the further case's error, is logged once and returned: a function that builds something logs its
  failure where it finds it ([Lesson 10, Step 6](lesson:10#step-6)).
- The log line's category is `Pipeline`, given once per file with `FRG_LOG_CATEGORY_FILE`
  ([Lesson 05, Step 5](lesson:5#step-5)). Lesson 21 gave `Pipeline.cpp` none.
- `Create` keeps the device's handle a second time, in `device_`: Step 11's `SaveToFile` needs it, and the deleter's
  copy is private to `UniqueHandle`.
- The deleter calls `vkDestroyPipelineCache` only when it has both a device and a handle. `UniqueHandle` calls it only
  when it holds a handle, and every deleter here has a device, so no test reaches the guard: checked only by reading it.

**Write** `FRG_LOG_CATEGORY_FILE`, `MakePipelineCacheCreateInfo`, the deleter, `Handle` and `Create`, in `Pipeline.cpp`.

@details Need a reminder? A private constructor and a static member
`PipelineCache()` is private, so other code cannot make an empty one. `Create` is a `static` member of the class, so it
may: inside a member, a local object of the class can be made and its private members set, which code outside the
class cannot do.
@end

@nudge
What does an empty span give for its size and its data pointer, and what does Vulkan make of a size of 0?

@nudge
`UniqueHandle` needs a handle and a deleter. Where does each come from in `Create`?

@nudge
Which member does Step 11 need that the deleter cannot share?

@mine

@seen Nine: the create info, and a cache made, holding its 32-byte header, moved and destroyed; `Create`'s flags reach
Vulkan (`EXTERNALLY_SYNCHRONIZED` gives the one validation error, 02892), and there is no other. A good place to stop.

## Step 11 · Save {quick sim=11} `Core::Result<void> SaveToFile(const std::filesystem::path& path) const;`

`SaveToFile` writes the cache's bytes, as the driver gives them, to a file. Vulkan gives a cache's bytes the way it
gives every list ([Lesson 10, Step 23](lesson:10#step-23)): `vkGetPipelineCacheData` with a null pointer says how many
there are. The same call with a [[buffer]] of that many fills it.

```
auto cache = PipelineCache::Create(device);
auto saved = cache->SaveToFile("saved.cache");
            // success. Info "Pipeline cache saved: <this folder>/saved.cache (32 bytes)"
            // saved.cache holds the 32 bytes, Step 3's header
auto failed = cache->SaveToFile("no_such_folder/x.cache");
            // FileNotFound: "could not write the pipeline cache to <this folder>/no_such_folder/x.cache"
            // and one Error record, in the Pipeline category
```

**The contract.** The bytes go to the file unchanged, and one Info line names the file in full with its size. A
failure (either call, or the file) is one Error, logged once and returned.

The full path is `std::filesystem::absolute(path).generic_string()`: a relative path in a log does not say which folder
the program ran in, and `generic_string` writes `/` on every system. The second call writes back how many bytes it
wrote, and that is the number that goes to the file. It may return `VK_INCOMPLETE` if the cache grew between the
calls (another thread building through it). That is a success, since "Any data written to pData is valid and can be
provided as the pInitialData member" (the specification, 1.4.357). Only a negative result is a failure.

@byhand
Q: Open the file as a text stream, `std::ofstream out(path)`. What would a blob byte of 10 become in the file?
A: {os|Two bytes, 13 and 10: on Windows a text stream writes every 10 that way.|On Windows two bytes, 13 and 10: a text stream there writes every 10 that way. On Linux it stays one byte, so a cache saved by such a version is right here and broken there.} Step 3's 32 bytes hold no 10, so the tests pass with a text stream (renders/mutations.out): checked only by reading it.
Q: A version that writes `path.generic_string()` in its Info line. What does `saved`'s line say?
A: `Pipeline cache saved: saved.cache (32 bytes)`, with no folder. The tests save to a full path, so they pass (renders/mutations.out); this trace's check catches it.
Q: A version that never checks whether the file opened and the write worked. What is `failed`?
A: A success, with an Info line for a file that was never written. The test of the folder that does not exist fails.
Q: A version that logs the failure again before returning it. How many Error records does `failed` leave?
A: 2. The test expects exactly one.

**Also required.**

- Open the file with `std::ios::binary`.
- A failed call is `Error(ErrorCode::VulkanCallFailed, "vkGetPipelineCacheData", result)`; a file that did not open,
  or a write that failed, is `Error(ErrorCode::FileNotFound, "could not write the pipeline cache to " + full)`,
  `FileNotFound` being the nearest code FRG has ("A shader or cache file could not be opened", `Result.hpp`).
- No test can make either call fail, or the cache grow between them: `VK_INCOMPLETE` taken as a failure passes every
  test (renders/mutations.out), so it is checked only by reading it.

**Write** `SaveToFile`, in `Pipeline.cpp`.

@details Need a reminder? Writing bytes, and a lambda
`std::ofstream out(path, std::ios::binary)` tests false when the file did not open. `out.write(p, n)` takes a
`const char*` and a signed `std::streamsize`, and returns the stream, which tests false when the write failed. A lambda,
`[&](int x) { return x + n; }`, is a function written inside another; `[&]` lets it use that function's variables.
@end

@mine

@seen Eleven: a saved file whose header is this device's, with its Info line; and a save into a folder that does not
exist, which fails with one Error naming the file.

## Step 12 · Load {think sim=12} `[[nodiscard]] static Core::Result<PipelineCache> FromFile(const Devices::Device& device, const std::filesystem::path& path);`

`FromFile` makes a cache from a file `SaveToFile` wrote, on this run or an earlier one. Step 11's `saved.cache` is
there; `driver.cache` is a copy with the UUID's last byte changed to b, and `junk.cache` holds 100 x's:

```
auto loaded = PipelineCache::FromFile(device, "saved.cache");
             // a cache. Info "Pipeline cache loaded: <this folder>/saved.cache (32 bytes)"
auto missing = PipelineCache::FromFile(device, "none.cache");
             // a cache. Warning "Pipeline cache <this folder>/none.cache does not exist yet: starting empty"
auto foreign = PipelineCache::FromFile(device, "driver.cache");
             // a cache. Warning "Pipeline cache <this folder>/driver.cache was saved by another driver version: starting empty"
auto junk = PipelineCache::FromFile(device, "junk.cache");
             // a cache. Warning "Pipeline cache <this folder>/junk.cache is not a pipeline cache this driver can read: starting empty"
```

**The contract.** A file whose header is this device's seeds the new cache, with one Info line. Anything else is one
Warning saying why, then `Create(device)`'s empty cache: the only error `FromFile` returns is `Create`'s.

The file is judged with `InspectCache` (Step 9) against `HeaderOf(device)`: the header this device writes, size 32,
version `VK_PIPELINE_CACHE_HEADER_VERSION_ONE`, and the vendor, device and UUID of `device.Properties()`. Only bytes
that pass reach Vulkan, through `MakePipelineCacheCreateInfo` (Step 10), which points into them. `WhyNot` turns a
verdict into its reason, each telling the reader what to do:

| What happened | WHY in "Pipeline cache FULLPATH WHY: starting empty" |
|---|---|
| the file does not open, and is not there | `does not exist yet` (a first run: nothing to do) |
| the file is there and does not open | `could not be read` (look at the file) |
| `WrongUuid` | `was saved by another driver version` (nothing to do) |
| `WrongVendor`, `WrongDevice` (a test changes each) | `was saved on another GPU` |
| `TooSmall`, `BadHeaderSize`, `BadVersion` (a test cuts a file to 16 bytes) | `is not a pipeline cache this driver can read` |
| `vkCreatePipelineCache` fails on usable bytes | `was refused by the driver` |

No test makes a file that is there and cannot be opened. On a file whose reading is denied to everyone, a copy of the
answer's two lines says `could not be read`. On a missing one it says `does not exist yet` (renders/perm47.out). In
your code that row is checked only by reading it. Vulkan took even the 100 x's (Step 4), so no run here reaches "refused":
that row is checked only by reading it too.

@byhand
Q: A version that hands the bytes to Vulkan without `InspectCache`. What does `junk` log?
A: Info `Pipeline cache loaded: <this folder>/junk.cache (100 bytes)`: Vulkan accepts the x's here (Step 4), and no Warning gives a reason.
Q: A `HeaderOf` that leaves out the vendor. What does `loaded` log?
A: A Warning, `... saved.cache was saved on another GPU: starting empty`: the file just saved is refused.
Q: A version that returns an error for a file that does not open. What is `missing`?
A: An error, where the program should have started with an empty cache. The test of the missing file fails.
Q: A `WhyNot` with one sentence for every verdict, `is not a pipeline cache this driver can read`. What does `foreign`'s Warning say?
A: That sentence, where a driver update needs nothing done. The test of each Warning's words fails.

**Also required.**

- `HeaderOf` and `WhyNot` go in an unnamed namespace above `FromFile`.
- The file is read whole with `std::ios::binary`: on Windows a text stream would turn each 13 10 back into 10{os||, and on Linux it changes nothing}. The
  saved 32 bytes hold neither, so this is checked only by reading it.
- "Does it exist?" uses `std::filesystem::exists(path, ec)`, the form with a `std::error_code` that does not throw.
- The cache made from the file is made as `Create` makes one, `device_` included. No test saves a loaded cache, so
  `device_` left unset there passes every test: checked only by reading it.
- That a usable blob reaches Vulkan is checked only by reading it: on the course's GPU a cache made from the file and an
  empty one hold the same 32 bytes (renders/mutations.out).

**Write** `HeaderOf`, `WhyNot` and `FromFile`, in `Pipeline.cpp`.

@details Need a reminder? Reading a whole file, and a function only this file sees
`std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());` reads every char of `in`.
Without the extra parentheses MSVC 19.51 reads the line as a function declaration, and the first use of `text` says
`error C2228: left of '.size' must have class/struct/union`. Step 9's trace made a `std::span<const std::byte>` with
`std::as_bytes`. A function inside `namespace { }` is seen only in its own file.
@end

@nudge
Which questions does the file have to pass, and in what order, before Vulkan may see its bytes?

@nudge
After every Warning, the program still needs a cache. Which function you have already written gives one?

@nudge
`HeaderOf` must match what `SaveToFile` wrote. Where did each of its fields come from there?

@mine

@seen Thirteen: a missing file and a file of x's each only warn and give a cache, and each rejected file's Warning
says why.

## Step 13 · The builder's cache {quick sim=13} `GraphicsPipelineBuilder& SetCache(VkPipelineCache cache);   GraphicsPipelineBuilder& SetCache(const PipelineCache& cache);`

Lesson 21's `Build` already hands the description's `cache` to `vkCreateGraphicsPipelines`; until now it was always
`VK_NULL_HANDLE`, no cache. The two setters fill it, from a `VkPipelineCache` or from FRG's own `PipelineCache`. Below,
`cache` is a `PipelineCache` from `Create` (Step 10), and `raw` is a made-up handle, 0x47, only to see it stored: no
pipeline is built with it.

```
GraphicsPipelineBuilder b;                       // b.Desc().cache: VK_NULL_HANDLE, no cache
b.SetCache(*cache);                              // b.Desc().cache: cache->Handle()
auto raw = reinterpret_cast<VkPipelineCache>(uintptr_t(0x47));
GraphicsPipelineBuilder c;
c.SetCache(raw).SetCullMode(CullMode::None);     // c.Desc().cache: 0x47, and the calls chain
```

**The contract.** `SetCache(VkPipelineCache)` stores the handle in `desc_.cache` and returns the builder.
`SetCache(const PipelineCache&)` passes its cache's `Handle()` to the other.

The description holds the handle, not the `PipelineCache` that owns it: the program keeps its `PipelineCache` alive for
as long as it builds through it, and saves it at the end.

@byhand
Q: A `SetCache(VkPipelineCache)` that stores nothing. What does `b.Desc().cache` hold after `b.SetCache(*cache)`?
A: `VK_NULL_HANDLE`: the `PipelineCache` form passes its handle to the one that stores nothing.

**Write** the two `SetCache`, in `GraphicsPipelineBuilder.cpp`.

@mine

@seen All fifteen: the description holds the cache, and a pipeline built through a cache that was saved, loaded and
built through again.

# Run the tests

## Step 14 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second this lesson's and every one before it:

```
cd frg
TestEngine.bat 47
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

**Done when** all 15 pass, and `TestEngine.bat 47 upto` passes too. Seven need your GPU; on a machine without one they
are skipped, and say so.

@box At work
A pipeline cache is an optimisation that must never change what a program does. The same pipelines are built, with or
without it. A test can only check what is around it, as this lesson's do. Whether it saves time is a question for
each GPU and driver, answered by timing a cold start and a warm one on that machine, with the driver's own disk cache
in mind (Step 6). A program can build its pipelines at start-up or on a loading screen, so that a missing or foreign
cache costs time there and not in the middle of play.
@end

# Going deeper

@details Merging caches, and a cache per thread
`vkMergePipelineCaches` adds the contents of other caches into one. A program can give each thread that builds
pipelines its own cache, created with `EXTERNALLY_SYNCHRONIZED` on a device with the feature (Step 7), and merge them
into one before saving. FRG does not do this: its `PipelineCache` is one cache that any thread may build through,
which the specification allows. Neither way was timed here: on the course's GPU there is nothing in the caches to
merge.
@end

# Where this shows up next

- [Lesson 55](lesson:55) writes the compute builder's two `SetCache`, the same as this lesson's.
