#include "Pch.hpp"   // the standard library, for this module (frg/src/Core/Pch.hpp)
#include <Core/Result.hpp>
#include <Core/VkNames.hpp>

namespace FRG::Core
{
//@@ step 15
namespace
{
// "File.cpp:18": the file's name without its directories, and the line.
std::string Place(const std::source_location& where)
{
    return std::filesystem::path(where.file_name()).filename().string() + ":" + std::to_string(where.line());
}
} // namespace

std::string_view NameOf(ErrorCode code) noexcept
{
    switch (code)
    {
    case ErrorCode::None:                 return "None";
    case ErrorCode::LoaderTooOld:         return "LoaderTooOld";
    case ErrorCode::VariantMismatch:      return "VariantMismatch";
    case ErrorCode::ExtensionMissing:     return "ExtensionMissing";
    case ErrorCode::LayerMissing:         return "LayerMissing";
    case ErrorCode::NoSuitableDevice:     return "NoSuitableDevice";
    case ErrorCode::FeatureUnsupported:   return "FeatureUnsupported";
    case ErrorCode::OutOfMemory:          return "OutOfMemory";
    case ErrorCode::FileNotFound:         return "FileNotFound";
    case ErrorCode::InvalidSpirv:         return "InvalidSpirv";
    case ErrorCode::VulkanCallFailed:     return "VulkanCallFailed";
    case ErrorCode::DeviceLostDuringWait: return "DeviceLostDuringWait";
    case ErrorCode::InvalidArgument:      return "InvalidArgument";
    case ErrorCode::NotSupported:         return "NotSupported";
    case ErrorCode::ValidationFailed:     return "ValidationFailed";
    case ErrorCode::ShaderCompileFailed:  return "ShaderCompileFailed";
    case ErrorCode::WindowMinimized:      return "WindowMinimized";
    case ErrorCode::Timeout:              return "Timeout";
    case ErrorCode::StepFailed:           return "StepFailed";
    }
    return "Unknown";   // a value outside the enumeration: cast in from a number
}

Error& Error::Context(std::string what, std::source_location where) &
{
    frames_.push_back({std::move(what), where});
    return *this;
}

Error&& Error::Context(std::string what, std::source_location where) &&
{
    frames_.push_back({std::move(what), where});
    return std::move(*this);
}

std::string Error::ToString() const
{
    // The error itself: "FileNotFound: shaders/shadow.frag  (File.cpp:18)", with " -> VK_ERROR_..." for a Vulkan call.
    std::string self = std::string(NameOf(code_)) + ": " + detail_;
    if (vk_ != VK_SUCCESS)
    {
        const std::string_view name = NameOf(vk_);
        self += " -> " + (name.empty() ? "VkResult(" + std::to_string(static_cast<int>(vk_)) + ")" : std::string(name));
    }
    self += "  (" + Place(where_) + ")";
    if (frames_.empty())
        return self;

    // The frames were added innermost first; the story is told outermost first.
    std::string out = frames_.back().what + "  (" + Place(frames_.back().where) + ")";
    for (size_t i = frames_.size() - 1; i-- > 0;)
        out += "\n<- " + frames_[i].what + "  (" + Place(frames_[i].where) + ")";
    return out + "\n<- " + self;
}
//@@ end

//@@ step 16
LogMessage& operator<<(LogMessage& message, const Error& error)
{
    return message << error.ToString();
}

LogMessage& operator<<(LogMessage&& message, const Error& error)
{
    return message << error.ToString();   // inside, message has a name, so it is an lvalue: the same call as above
}
//@@ end

//@@ step 35
Result<void>::Result(bool succeeded, std::source_location where)
{
    if (!succeeded)                               // true: nothing to do, the error stays None (success)
        error_ = Error{ErrorCode::StepFailed, "an earlier step failed: its error was logged where it happened", where};
}

Result<void> Ok() noexcept
{
    return {};                                    // a default-made Result<void>: no error, so success
}

Result<void> Failed(ErrorCode code, std::string detail, std::source_location where)
{
    Error error{code, std::move(detail), where};
    LogError(where) << LogCategoryName{"Failed"} << error << End();   // logged here, where the failure is found
    return error;
}
//@@ end
} // namespace FRG::Core
