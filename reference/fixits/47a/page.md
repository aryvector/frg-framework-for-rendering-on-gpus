kind: debug
title: Every start is a first start
whose: a colleague's code

A colleague's `CacheFile.hpp` loads a program's pipeline cache at start-up: "a stale cache only costs time, so delete it
before the engine sees it". `LoadCache` reads the file's 32-byte header into its own `SavedHeader`, compares it with
this device's, removes a file that does not match, and then loads with your `PipelineCache::FromFile`. `main.cpp` starts
your Lesson 47 engine twice over one file, as a program run twice would: each start calls `LoadCache`, and the first
shutdown saves with `SaveToFile`. It passes when the file is still there after the second start's `LoadCache`, the
second start loads it (the Info line "Pipeline cache loaded", and no Warning), and the validation layer reports nothing.
It builds on your Lesson 47, so FixIt runs it only once `TestEngine.bat 47` has passed. Fix `CacheFile.hpp`; leave
`main.cpp` as it is.

@output
The first shutdown saves the file, and the second start removes it: the engine then says it "does not exist yet",
exactly as at the first start. The cache this program saved, on this GPU, with this driver, is judged stale. The file
is in your temporary folder, `std::filesystem::temp_directory_path()`; above it is written `%TEMP%`, and on your
machine the log names the folder in full.

@hint1
Lesson 47, Step 3: in what order are the five fields of a cache's header? Compare it with `SavedHeader`.

@hint2
`SavedHeader` puts `headerVersion` first, so the copy reads the blob's first four bytes, the header's size 32, as the
version, and the next four, version 1, as the size. 1 is not 32, so every file is stale, on every GPU. The engine's own
`InspectCache` (Lesson 47, Step 9) reads the fields in the header's order and would have said `Usable`.

@answer
```
struct SavedHeader
{
    uint32_t headerSize;
    uint32_t headerVersion;
    uint32_t vendorId;
    uint32_t deviceId;
    uint8_t  uuid[16];
};
```

The fields in the header's own order: size, version, vendor, device, UUID. A better fix still is to drop `IsStale` and
the removal: `FromFile` already judges the file with `InspectCache`, starts empty when it is foreign, and says why in
its Warning, which the removal hid ("does not exist yet" where it would have said "was saved by another driver
version").
