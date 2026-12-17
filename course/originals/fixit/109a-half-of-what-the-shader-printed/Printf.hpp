// A colleague's reader of debug printf messages, for Lesson 109's tests: the words a shader printed, taken from the
// layer's message, which reads "vkQueueSubmit(): pSubmits[0] DebugPrintf:", a line break, then what the shader printed.
#pragma once

#include <string>
#include <string_view>

namespace colleague
{

// What the shader printed. It is given only VVL-DEBUG-PRINTF messages; Lesson 109's PrintfText checks that too.
inline std::string PrintedText(std::string_view message)
{
    const size_t newline = message.rfind('\n');   // the shader's words follow the line break
    if (newline == std::string_view::npos) return {};
    return std::string(message.substr(newline + 1u));
}

} // namespace colleague
