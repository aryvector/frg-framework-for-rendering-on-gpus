// A colleague's message: what one device sends another so that it can import memory. In a real program it would go
// to another process; here both devices are in one process, and the message is passed by value. It carries what
// vkAllocateMemory takes for an import, the handle, the size and the memory type, and the exporter's identifiers,
// which the import is checked against.
#pragma once

#include <GpuMemory/ExternalMemory.hpp>

#include <cstdint>

#ifdef _WIN32
using Handle = void*;   // the NT handle (a HANDLE)
#else
using Handle = int;     // the file descriptor
#endif

struct Message
{
    Handle       handle{};
    VkDeviceSize bytes{0u};
    uint32_t     memoryType{0u};
    FRG::GpuMemory::DeviceIds ids;  // the exporter's: an opaque import is refused without them
};

// The exporter's side.
inline Message MakeMessage(const FRG::GpuMemory::ExportedMemory& exported)
{
    Message m;
#ifdef _WIN32
    m.handle = exported.win32Handle;
#else
    m.handle = exported.fd;
#endif
    m.bytes = exported.allocationSize;
    m.memoryType = exported.memoryTypeIndex;
    m.ids = exported.ids;
    return m;
}

// The importer's side: the export again, from the message.
inline FRG::GpuMemory::ExportedMemory ReadMessage(const Message& m)
{
    FRG::GpuMemory::ExportedMemory e;
#ifdef _WIN32
    e.win32Handle = m.handle;
    e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
#else
    e.fd = m.handle;
    e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
#endif
    e.allocationSize = m.bytes;
    e.memoryTypeIndex = m.memoryType;
    e.ids = m.ids;
    return e;
}
