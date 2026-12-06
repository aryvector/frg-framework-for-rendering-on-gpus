// A colleague's reader of debug printf messages, for Lesson 109's tests: the words a shader printed, taken from the
// layer's message, which reads "Validation Information: [ WARNING-DEBUG-PRINTF ] | MessageID = 0x... | vkQueueSubmit():
// <what the shader printed>".
#pragma once

#include <string>
#include <string_view>

namespace colleague
{

// What the shader printed. It is given only WARNING-DEBUG-PRINTF messages; Lesson 109's PrintfText checks that too.
inline std::string PrintedText(std::string_view message)
{
    const size_t id = message.find("MessageID = ");   // the shader's words follow the bar after the ID
    if (id == std::string_view::npos) return {};
    const size_t bar = message.find("| ", id);
    if (bar == std::string_view::npos) return {};
    std::string_view text = message.substr(bar + 2u);
    const size_t call = text.find("(): ");
    if (text.starts_with("vk") && call != std::string_view::npos) text.remove_prefix(call + 4u);   // the call it came from
    while (!text.empty() && text.front() == ' ') text.remove_prefix(1u);
    return std::string(text);
}

} // namespace colleague
