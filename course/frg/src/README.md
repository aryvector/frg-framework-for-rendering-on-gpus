# src/

Your implementation files live here. FRG ships headers only.

There is one folder per module, matching the folders in `include/`. Each
implementation goes in its module's folder, named after its header:

```
src/
  Core/
    Pch.hpp             <- given: the standard library headers this module uses
    Macros.hpp          <- given: the engine's macros (FRG_CHECK, FRG_TRY, FRG_LOG_CATEGORY, ...); every
                           module's Pch.hpp includes it. Apps are built with include/ only and never see it.
    Log.cpp             <- Log.hpp's ordinary functions
  Devices/
    Pch.hpp
    Instance.cpp        <- Instance.hpp's member functions
    Device.cpp
  GpuMemory/
    Pch.hpp
    MemoryAllocator.cpp
  ...
```

Each module is also a namespace, named as its folder: `Devices/Device.hpp` declares `FRG::Devices::Device`. A `.cpp`
puts its definitions inside its module's namespace, and names the other modules it uses with `using namespace`
lines above it:

```cpp
#include "Pch.hpp"                 // the standard library, for this module
#include <GpuMemory/MemoryAllocator.hpp>

using namespace FRG::Core;         // Result, Error, the log
using namespace FRG::Devices;      // Device

namespace FRG::GpuMemory
{
// ... MemoryAllocator.hpp's functions ...
} // namespace FRG::GpuMemory
```

Some headers need no `.cpp`: `UniqueHandle.hpp` is a template and `ApiVersion.hpp`
is `constexpr`, so their definitions belong in the header itself.

Each `.cpp` starts with its module's `Pch.hpp`, then the engine headers it needs:

```cpp
#include "Pch.hpp"                 // the standard library, for this module
#include <Devices/Device.hpp>
```

The build scripts compile every `.cpp` they find in this folder and its module
folders, so adding a file is all it takes.

The rule for which goes where is in the implementation section at the bottom of
each header. Short version: `constexpr` and templates must be defined in the
header, because the compiler needs their bodies at every use. Everything else is
better in a `.cpp`, so that changing a body does not rebuild every file that
includes the header.
