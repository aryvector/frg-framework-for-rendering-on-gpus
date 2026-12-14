// A colleague's message: what one device sends another so that it can import memory. In a real program it would go
// to another process; here both devices are in one process, and the message is passed by value. It carries what
// vkAllocateMemory takes for an import, the NT handle, the size and the memory type, and the exporter's identifiers,
// which the import is checked against.
#pragma once

#include <GpuMemory/ExternalMemory.hpp>

#include <cstdint>

struct Message
{
    void*        handle{nullptr};   // the NT handle (a HANDLE)
    VkDeviceSize bytes{0u};
    uint32_t     memoryType{0u};
    FRG::GpuMemory::DeviceIds ids;  // the exporter's: an OPAQUE_WIN32 import is refused without them
};

// The exporter's side.
inline Message MakeMessage(const FRG::GpuMemory::ExportedMemory& exported)
{
    Message m;
    m.handle = exported.win32Handle;
    m.bytes = exported.allocationSize;
    m.memoryType = exported.memoryTypeIndex;
    m.ids = exported.ids;
    return m;
}

// The importer's side: the export again, from the message.
inline FRG::GpuMemory::ExportedMemory ReadMessage(const Message& m)
{
    FRG::GpuMemory::ExportedMemory e;
    e.win32Handle = m.handle;
    e.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
    e.allocationSize = m.bytes;
    e.memoryTypeIndex = m.memoryType;
    e.ids = m.ids;
    return e;
}
