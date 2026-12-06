// A colleague's message: what one device sends another so that it can import memory. In a real program it would go
// through a socket to another process; here both devices are in one process, and the message is passed by value. It
// carries what vkAllocateMemory takes for an import, the file descriptor, the size and the memory type, and the
// exporter's identifiers, which the import is checked against.
#pragma once

#include <GpuMemory/ExternalMemory.hpp>

#include <cstdint>

struct Message
{
    int          fd{-1};
    VkDeviceSize bytes{0u};
    uint32_t     memoryType{0u};
    FRG::GpuMemory::DeviceIds ids;           // the exporter's: an OPAQUE_FD import is refused without them
};

// The exporter's side.
inline Message MakeMessage(const FRG::GpuMemory::ExportedMemory& exported)
{
    Message m;
    m.fd = exported.fd;
    m.bytes = exported.allocationSize;
    m.memoryType = exported.memoryTypeIndex;
    m.ids = exported.ids;
    return m;
}

// The importer's side: the export again, from the message.
inline FRG::GpuMemory::ExportedMemory ReadMessage(const Message& m)
{
    FRG::GpuMemory::ExportedMemory e;
    e.fd = m.fd;
    e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    e.allocationSize = m.bytes;
    e.memoryTypeIndex = m.memoryType;
    e.ids = m.ids;
    return e;
}
