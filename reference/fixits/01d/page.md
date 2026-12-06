kind: debug
title: The loader waits on the fence
whose: a colleague's code

A colleague's start-up loader, `UploadMesh` in `MeshUpload.hpp`, uploads a mesh through a staging buffer and returns a
fence. Their comment says the caller waits on that fence before drawing, "so the upload is always finished in time".
`main.cpp` uploads 32 MiB and checks one rule before it waits: the staging buffer the
copy reads must still exist until the fence says the copy has run. It counts the allocator's live allocations to see.
It builds on your Lesson 15, so FixIt runs it only once `TestEngine 15` has passed. Fix `MeshUpload.hpp`; leave
`main.cpp` and `UploadCheck.hpp` as they are.

@output
This run is on lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, with the SDK 1.4.357 validation layer. The copy had
already run by the time `main.cpp` asked, so its own check could not see the mistake; the count, 1 before and 1 after,
still shows that the staging buffer's memory went back. The validation layer caught the mistake at the moment it happened:
`vkDestroyBuffer` on a buffer still in use by a command buffer (`VUID-vkDestroyBuffer-buffer-00922`). FRG's own
messenger returns `VK_FALSE`, so the layer only reports: the buffer is destroyed all the same. On a slower device the
copy may still be running when `main.cpp` asks, and then its own line says so too; no other device was run here.

@hint1
Lesson 15, Step 6 says how long a staging buffer must live, and why `StageUpload` returns it instead of destroying it.
In `UploadMesh`, find the line where `staging` is destroyed. Nothing in the file says "destroy": look for where its
scope ends.

@hint2
`staging` is a local `FRG::Resources::Buffer`, so its destructor runs at `return done;`, and it gives its memory back to the
allocator there: the count after the call is the same as before. Nothing guarantees that the copy has run at that moment:
the fence has not been waited on, so the GPU may not have read those bytes yet. Waiting on the fence afterwards does not help, because the buffer was gone
before the wait began. `UploadMesh` has to hand the staging buffer to its caller with the fence, so the caller can keep
it until the wait. `UploadCheck.hpp` says what it accepts: a `FRG::Sync::Fence`, or a struct with a member named `fence`.

@answer
Return both, in one struct:

```
struct PendingUpload final
{
    FRG::Sync::Fence  fence;      // signalled when the copy has run
    FRG::Resources::Buffer staging;    // the copy reads it until then
};

inline FRG::Core::Result<PendingUpload> UploadMesh(const FRG::Devices::Device& device, FRG::GpuMemory::MemoryAllocator& allocator, FRG::Commands::CommandPool& pool,
                                             FRG::Resources::Buffer& destination, std::span<const std::byte> bytes)
{
    // ... the body as it was, up to the submit ...
    return PendingUpload{std::move(done), std::move(staging)};
}
```

Now the live count goes from 1 before the call (the mesh) to 2 after it (the mesh and the staging buffer), as the fixed
run prints, and the staging buffer lives as
long as the caller keeps the `PendingUpload`: past the wait, as `main.cpp` does. Both members are moved, because a
`FRG::Resources::Buffer` and a `FRG::Sync::Fence` own Vulkan objects and cannot be copied. The command buffer from `AllocatePrimary` is
not freed here either; the pool frees it when the pool is destroyed, so it is not part of this bug.

A fix that works but misses the point: waiting on the fence inside `UploadMesh` before returning keeps the staging
buffer alive long enough, but every upload then stalls the CPU until the GPU has finished, which is what returning a
fence was meant to avoid.
