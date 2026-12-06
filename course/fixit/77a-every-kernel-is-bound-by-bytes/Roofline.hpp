// A colleague's roofline, from Lesson 77's measurements of a kernel: how many FLOPs and bytes it does, and the GPU's two
// ceilings. "Intensity is bytes over FLOPs; a kernel is bytes-bound below the ridge."
#pragma once

#include <algorithm>

namespace colleague
{

struct Kernel { double flops; double bytes; };

/// FLOPs a byte.
inline double Intensity(const Kernel& k) { return k.bytes / k.flops; }

/// The FLOPs a second the kernel can reach: the lower of the arithmetic ceiling and the bytes a second times its intensity.
inline double Attainable(const Kernel& k, double bytesPerSecond, double flopsPerSecond)
{
    return std::min(flopsPerSecond, bytesPerSecond * Intensity(k));
}

/// Whether the kernel's time is set by its bytes.
inline bool BytesBound(const Kernel& k, double bytesPerSecond, double flopsPerSecond)
{
    return bytesPerSecond * Intensity(k) < flopsPerSecond;
}

} // namespace colleague
