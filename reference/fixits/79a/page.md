kind: debug
title: The same GPU is refused
whose: a colleague's message

A colleague's `Message.hpp` is what one device sends another so it can import memory: the file descriptor, the size
and the memory type, all that `vkAllocateMemory` takes for an import. `main.cpp` makes two devices on the same GPU;
the first allocates a buffer's memory with your Lesson 79 `AllocateExportable`, writes 1 to 250 into it and exports it
with your `ExportMemoryFd`; a `Message` carries the export to the second, which imports it with your `ImportMemoryFd`
and reads it. It passes when the second reads 1 to 250 and the validation layer says nothing. It builds on your Lesson
79, so FixIt runs it only once `TestEngine 79` has passed. Fix `Message.hpp`; leave `main.cpp` as it is.

@output
Your `ImportMemoryFd` refuses the import: the deviceUUIDs differ, and the driverUUIDs. Both devices are on one GPU.

@hint1
Lesson 79, Step 4: for `OPAQUE_FD`, what must match between the exporter and the importer? Then: where does the
importer's `ExportedMemory` get the exporter's side of it?

@hint2
The import is checked against the exporter's `deviceUUID` and `driverUUID`, which travel in `ExportedMemory::ids`. The
colleague's message carries only what `vkAllocateMemory` needs, so `ReadMessage` leaves the identifiers at all zeros,
and no real device has those.

@answer
```
struct Message
{
    int          fd{-1};
    VkDeviceSize bytes{0u};
    uint32_t     memoryType{0u};
    FRG::GpuMemory::DeviceIds ids;           // the exporter's: an OPAQUE_FD import is refused without them
};
```

With `m.ids = exported.ids;` in `MakeMessage` and `e.ids = m.ids;` in `ReadMessage`. Vulkan's call takes no
identifiers, but the rule needs them: an `OPAQUE_FD` handle crosses only between devices whose two identifiers match,
and only the exporter knows its own.
