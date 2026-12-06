// VertexWrite.hpp - a colleague's helper for writing vertex data straight into a host-visible buffer.
// "Bounds-checked: a write that does not fit is refused, so it can never land in another buffer's memory."
#pragma once
#include <Resources/Buffer.hpp>
#include <cstring>
#include <span>

inline bool FitsIn(VkDeviceSize bufferSize, VkDeviceSize offset, VkDeviceSize count)
{
    return offset <= bufferSize && count <= bufferSize - offset;     // never their sum, which can wrap round
}

inline FRG::Core::Result<void> WriteVertices(FRG::Resources::Buffer& buffer, std::span<const std::byte> bytes, VkDeviceSize offset)
{
    if (!buffer.IsHostVisible())
        return FRG::Core::Error(FRG::Core::ErrorCode::InvalidArgument, "the buffer is not host visible");
    if (!FitsIn(buffer.Size(), offset, bytes.size()))
        return FRG::Core::Error(FRG::Core::ErrorCode::InvalidArgument, "the write does not fit in the buffer");
    std::memcpy(static_cast<std::byte*>(buffer.MappedData()) + offset, bytes.data(), bytes.size());
    return {};
}
