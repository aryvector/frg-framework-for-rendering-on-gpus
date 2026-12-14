// UploadCheck.hpp - given; main.cpp uses it. Asks an upload whether its copy has run, and waits for it, whatever
// UploadMesh returns: a FRG::Sync::Fence, or a struct of yours with a member named fence.
#pragma once
#include <Sync/Sync.hpp>

template <typename Upload>
const FRG::Sync::Fence& FenceOf(const Upload& upload)
{
    if constexpr (requires { upload.IsSignalled(); }) return upload;
    else if constexpr (requires { upload.fence.IsSignalled(); }) return upload.fence;
    else static_assert(sizeof(Upload) == 0, "UploadMesh should return a FRG::Sync::Fence, or a struct with a member named fence");
}
template <typename Upload> bool UploadDone(const Upload& upload) { return FenceOf(upload).IsSignalled(); }
template <typename Upload> bool WaitForUpload(const Upload& upload) { return static_cast<bool>(FenceOf(upload).Wait()); }
