#include "Pch.hpp"   // the standard library, for this module (frg/src/Shaders/Pch.hpp)
#include <Shaders/PipelineVariants.hpp>



namespace FRG::Shaders
{
//@@ step 12
VkSpecializationInfo Specialization::Info() const noexcept
{
    VkSpecializationInfo info{};
    info.mapEntryCount = static_cast<uint32_t>(entries.size());
    info.pMapEntries = entries.data();
    info.dataSize = data.size() * sizeof(VkBool32);             // in bytes: each value is four
    info.pData = data.data();
    return info;
}
//@@ end
} // namespace FRG::Shaders
